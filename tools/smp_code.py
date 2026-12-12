#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Lossless coding of the built-in IMA ADPCM sample data (gen_samples.py's header -> the firmware's header).

The built-in sets are stored as the same IMA ADPCM nibbles, each written with a canonical Huffman code of at most
MAXLEN bits chosen by its context: the previous nibble | the sign bit of the one before << 4 (32 code tables). The
decoder (eng_sample.c smp_code_next) gives back exactly the nibbles gen_samples.py made, so every sound is unchanged;
code_header() checks that for every nibble before it writes anything.

Layout (eng_sample.c reads it):
  - every zone's data ("run": zones may share one, PERC's GM aliases) is cut into blocks of BLOCK samples (GRAIN's
    seek grid, eng_grain.c GR_SEG); a block starts on a byte, its first bit says how it is stored (0 coded, 1 raw:
    4 bits a nibble, when coding would not make it smaller), and the context starts at 0;
  - codes are read LSB first from a 16-bit window: the decoder may read 2 bytes past the last code (2 pad bytes);
  - SMP_ZONES[].off is the byte where the zone's run starts in SMP_DATA (now the coded stream);
  - SMP_BLK[SMP_ZBLK[zone] + k]: block k's byte offset from the run's start (a seek: GRAIN);
  - SMP_LOOPCUR[zone]: the decoder's cursor at the loop start (bit | context << 24 | raw << 29), 0 if not looped;
  - SMP_LUT[context][next MAXLEN bits] = symbol | length << 4.
Anything in SMP_DATA that no zone covers (SLICE's BREAK, FELUCCA_SLICE=1) is kept raw after the coded stream.
"""
import collections
import re

BLOCK = 256          # samples a block (= eng_grain.c GR_SEG)
MAXLEN = 7           # longest code (the LUT: 2^MAXLEN entries a context)
NCTX = 32
CUR_RAW = 1 << 29


def ctx_of(seg, p):
    prev = seg[p - 1] if p >= 1 else 0
    prev2 = seg[p - 2] if p >= 2 else 0
    return prev | ((prev2 & 8) << 1)


def ctx_next(ctx, c):
    return c | ((ctx & 8) << 1)


def lengths_limited(freq, maxlen):
    """package-merge: optimal code lengths <= maxlen (every symbol has freq > 0)"""
    leaves = sorted((freq[s], (s,)) for s in range(16))
    cur = list(leaves)
    for _ in range(maxlen - 1):
        pk = [(cur[i][0] + cur[i + 1][0], cur[i][1] + cur[i + 1][1]) for i in range(0, len(cur) - 1, 2)]
        cur = sorted(leaves + pk, key=lambda x: (x[0], x[1]))
    ln = collections.Counter()
    for _, ss in cur[:2 * 16 - 2]:
        for s in ss:
            ln[s] += 1
    return [ln[s] for s in range(16)]


def canonical(lens):
    """symbol -> (code read LSB first, length)"""
    code, prev, out = 0, 0, {}
    for l, s in sorted((lens[s], s) for s in range(16)):
        code <<= (l - prev)
        prev = l
        out[s] = (int(format(code, f'0{l}b')[::-1], 2), l)
        code += 1
    return out


def nibbles(data, off, n):
    return [(data[off + (p >> 1)] >> 4) if p & 1 else (data[off + (p >> 1)] & 15) for p in range(n)]


class Decoder:
    """eng_sample.c smp_code_next, literally (the check runs this, the firmware runs the C)"""
    def __init__(self, stream, lut, cur, pos):
        self.s, self.lut, self.cur, self.pos = stream, lut, cur, pos

    def next(self):
        c = self.cur
        if not (self.pos & (BLOCK - 1)):
            bit = ((c & 0xFFFFFF) + 7) & ~7
            c = (bit + 1) | ((self.s[bit >> 3] & 1) << 29)
        bit = c & 0xFFFFFF
        w = (self.s[bit >> 3] | self.s[(bit >> 3) + 1] << 8) >> (bit & 7)
        if c & CUR_RAW:
            code, ln = w & 15, 4
        else:
            e = self.lut[(c >> 24) & 31][w & ((1 << MAXLEN) - 1)]
            code, ln = e & 15, e >> 4
        self.cur = (bit + ln) | (ctx_next((c >> 24) & 31, code) << 24) | (c & CUR_RAW)
        self.pos += 1
        return code


def code(data, zones, extra_ranges=()):
    """data: the raw SMP_DATA; zones: [(off, n, ls, looped)]; extra_ranges: raw byte ranges kept (start, end).
    -> dict(stream, lut, blk, zblk, loopcur, zoff, extra_off, stats); raises on any mismatch"""
    runs = {}
    for off, n, _, _ in zones:
        if runs.setdefault(off, n) != n:
            raise ValueError(f"smp_code: two zones at {off} with different lengths")
    order = sorted(runs)
    nib = {off: nibbles(data, off, runs[off]) for off in order}
    freq = [collections.Counter({s: 1 for s in range(16)}) for _ in range(NCTX)]
    for off in order:
        x = nib[off]
        for b0 in range(0, len(x), BLOCK):
            seg = x[b0:b0 + BLOCK]
            for p, c in enumerate(seg):
                freq[ctx_of(seg, p)][c] += 1
    codes = [canonical(lengths_limited(f, MAXLEN)) for f in freq]
    lut = [[0] * (1 << MAXLEN) for _ in range(NCTX)]
    for k in range(NCTX):
        for s, (cd, l) in codes[k].items():
            for hi in range(1 << (MAXLEN - l)):
                lut[k][cd | (hi << l)] = s | (l << 4)

    stream, run_off, run_blk, blk = bytearray(), {}, {}, []
    nraw = 0
    for off in order:
        x = nib[off]
        run_off[off] = len(stream)
        run_blk[off] = len(blk)
        for b0 in range(0, len(x), BLOCK):
            seg = x[b0:b0 + BLOCK]

            def pack(raw):
                acc, nb, out = raw, 1, bytearray()
                for p, c in enumerate(seg):
                    cd, l = (c, 4) if raw else codes[ctx_of(seg, p)][c]
                    acc |= cd << nb
                    nb += l
                    while nb >= 8:
                        out.append(acc & 255)
                        acc >>= 8
                        nb -= 8
                if nb:
                    out.append(acc & 255)
                return out
            coded, raw = pack(0), pack(1)
            rel = len(stream) - run_off[off]
            if rel > 0xFFFF:
                raise ValueError("smp_code: a zone's coded data passes 64 KiB (SMP_BLK is 16-bit)")
            blk.append(rel)
            if len(coded) >= len(raw):
                stream += raw
                nraw += 1
            else:
                stream += coded
    coded_len = len(stream)
    extra_off = []
    for a, b in extra_ranges:                       # raw data outside the zones (SLICE's BREAK), kept as it is
        extra_off.append(len(stream))
        stream += data[a:b]
    stream += b"\0\0"                               # the decoder's 16-bit window reads past the last code
    if len(stream) * 8 >= 1 << 24:
        raise ValueError("smp_code: the stream passes the cursor's 24 bits")

    # the check: every nibble from every block start (so from every zone start), and every loop around twice
    def dec_at(off, pos):
        return Decoder(stream, lut, (run_off[off] + blk[run_blk[off] + pos // BLOCK]) * 8, pos // BLOCK * BLOCK)
    for off in order:
        x = nib[off]
        d = dec_at(off, 0)
        for p in range(len(x)):
            if d.next() != x[p]:
                raise ValueError(f"smp_code: run at {off}, sample {p} decodes wrong")
        for k in range(1, (len(x) + BLOCK - 1) // BLOCK):
            d = dec_at(off, k * BLOCK)
            if [d.next() for _ in range(min(BLOCK, len(x) - k * BLOCK))] != x[k * BLOCK:(k + 1) * BLOCK]:
                raise ValueError(f"smp_code: run at {off}, block {k} decodes wrong")
    loopcur = []
    for off, n, ls, looped in zones:
        if not looped:
            loopcur.append(0)
            continue
        d = dec_at(off, ls)                         # the state at ls: from its block's start
        for _ in range(ls % BLOCK):
            d.next()
        loopcur.append(d.cur)
        x = nib[off]
        for _ in range(2):                          # play the loop twice from the stored cursor
            d2 = Decoder(stream, lut, loopcur[-1], ls)
            if [d2.next() for _ in range(n - ls)] != x[ls:n]:
                raise ValueError(f"smp_code: loop of the zone at {off} decodes wrong")
    zblk = [run_blk[off] for off, _, _, _ in zones]
    zoff = [run_off[off] for off, _, _, _ in zones]
    raw_len = sum((runs[o] + 1) // 2 for o in order)
    stats = dict(raw=raw_len, coded=coded_len, lut=NCTX << MAXLEN, blk=2 * len(blk), blocks=len(blk), nraw=nraw,
                 loop=4 * len(zones), zblk=2 * len(zones))
    return dict(stream=bytes(stream), lut=lut, blk=blk, zblk=zblk, loopcur=loopcur, zoff=zoff, extra_off=extra_off,
                stats=stats)


ZONE_RE = re.compile(r"static const smp_zone_t SMP_ZONES\[\] = \{\n(.*?)\n\};", re.S)
DATA_RE = re.compile(r"static const uint8_t SMP_DATA\[\d+\] = \{\n(.*?)\n\};", re.S)
BREAK_RE = re.compile(r"(#define SLC_BREAK_INIT \{\d+, \d+, 1, \d+, \{\{)(\d+)(, 0, (\d+)\}\})")


def code_header(text):
    """gen_samples.py's header (raw ADPCM) -> the same header with SMP_DATA coded and the decoder's tables"""
    data = bytes(int(v) for v in re.findall(r"\d+", DATA_RE.search(text).group(1)))
    rows = [ln.strip() for ln in ZONE_RE.search(text).group(1).split("\n")]
    vals = [[int(v) for v in re.findall(r"-?\d+", r)] for r in rows]
    zones = [(v[0], v[1], v[2], v[10]) for v in vals]
    if not any(n for _, n, _, _ in zones):          # no sample material: nothing to code
        return text.replace("#pragma once", "#pragma once\n#define SMP_CODED 0", 1), None
    m = BREAK_RE.search(text)
    extra = [(int(m.group(2)), int(m.group(2)) + (int(m.group(4)) + 1) // 2)] if m else []
    if "SLC_BREAK_INIT {0}" not in text and not m:
        raise ValueError("smp_code: SLICE's BREAK is in the header but its offset was not found: its data would be lost")
    covered = max([o + (n + 1) // 2 for o, n, _, _ in zones] + [b for _, b in extra])
    if len(data) - covered > 1:                     # (each sample ends on an even offset: one pad byte at most)
        raise ValueError(f"smp_code: {len(data) - covered} B of SMP_DATA past every zone and BREAK: not coded, not kept")
    r = code(data, zones, extra)

    def arr(decl, items, per=24):
        lines = [", ".join(map(str, items[i:i + per])) + "," for i in range(0, len(items), per)]
        return [decl + " = {"] + ["    " + ln for ln in lines] + ["};"]
    out = []
    s = r["stream"]
    # its own section, placed last in the image (firmware/app.ld .smp_data; the host tests define __attribute__ away)
    out += [f'static const uint8_t SMP_DATA[{len(s)}] __attribute__((section(".smp_data"))) = {{']
    out += ["    " + ",".join(map(str, s[i:i + 32])) + "," for i in range(0, len(s), 32)] + ["};"]
    text = text[:DATA_RE.search(text).start()] + "\n".join(out) + text[DATA_RE.search(text).end():]
    new_rows = []
    for v, row, zo in zip(vals, rows, r["zoff"]):
        new_rows.append("    " + row.replace(f"{{{v[0]},", f"{{{zo},", 1))
    zm = ZONE_RE.search(text)
    zones_txt = "static const smp_zone_t SMP_ZONES[] = {\n" + "\n".join(new_rows) + "\n};"
    st = r["stats"]
    tables = [f"/* tools/smp_code.py: the built-in sets coded losslessly ({st['raw']} B of ADPCM -> {st['coded']} B, "
              f"{st['blocks']} blocks, {st['nraw']} raw) */",
              "#define SMP_CODED 1", f"#define SMP_BLOCK_LOG2 {BLOCK.bit_length() - 1}", f"#define SMP_CODE_BITS {MAXLEN}"]
    tables += [f"static const uint8_t SMP_LUT[{NCTX}][{1 << MAXLEN}] = {{"]
    tables += ["    {" + ",".join(map(str, row)) + "}," for row in r["lut"]] + ["};"]
    tables += arr(f"static const uint16_t SMP_BLK[{len(r['blk'])}]", r["blk"])
    tables += arr(f"static const uint16_t SMP_ZBLK[{len(r['zblk'])}]", r["zblk"])
    tables += arr(f"static const uint32_t SMP_LOOPCUR[{len(r['loopcur'])}]", r["loopcur"], 8)
    text = text[:zm.start()] + zones_txt + "\n" + "\n".join(tables) + text[zm.end():]
    if m:                                           # SLICE's BREAK: its raw data moved after the coded stream
        text = BREAK_RE.sub(lambda mm: f"{mm.group(1)}{r['extra_off'][0]}{mm.group(3)}", text, count=1)
    return text, st
