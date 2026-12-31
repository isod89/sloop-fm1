# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
"""Minimal LZ4 *block* format (no frame), written for the Felucca loader
wrapper: greedy hash-chain-free compressor and a decoder for self-checks.
Spec: https://github.com/lz4/lz4/blob/dev/doc/lz4_Block_format.md
(min match 4, last 5 bytes literals, last match starts >= 12 bytes before the end)."""


def compress(src: bytes) -> bytes:
    n = len(src)
    mv = memoryview(src)
    out = bytearray()
    out_append = out.append
    out_extend = out.extend
    table = {}
    table_get = table.get
    anchor = 0
    i = 0
    limit = n - 12                                  # matches must start before this
    mlimit = n - 5
    while i < limit:
        key = src[i:i + 4]
        cand = table_get(key)
        table[key] = i
        if cand is None or i - cand > 65535:
            i += 1
            continue
        mlen = 4                                    # extend; leave the last 5 bytes as literals
        while i + mlen < mlimit and src[cand + mlen] == src[i + mlen]:
            mlen += 1
        ll = i - anchor
        ml = mlen - 4
        out_append(((ll if ll < 15 else 15) << 4) | (ml if ml < 15 else 15))
        if ll >= 15:
            r = ll - 15
            while r >= 255:
                out_append(255)
                r -= 255
            out_append(r)
        if ll:
            out_extend(mv[anchor:i])
        off = i - cand
        out_append(off & 0xFF)
        out_append(off >> 8)
        if ml >= 15:
            r = ml - 15
            while r >= 255:
                out_append(255)
                r -= 255
            out_append(r)
        i += mlen
        anchor = i
    ll = n - anchor                                 # final literal run
    out_append((ll if ll < 15 else 15) << 4)
    if ll >= 15:
        r = ll - 15
        while r >= 255:
            out_append(255)
            r -= 255
        out_append(r)
    if ll:
        out_extend(mv[anchor:])
    return bytes(out)


def decompress(blk: bytes, prefix: bytes = b"") -> bytes:
    n = len(blk)
    mv = memoryview(blk)
    out = bytearray(prefix)
    out_extend = out.extend
    i = 0
    while i < n:
        tok = blk[i]
        i += 1
        ll = tok >> 4
        if ll == 15:
            while True:
                if i == n:
                    raise ValueError("truncated LZ4 length")
                b = blk[i]
                i += 1
                ll += b
                if b != 255:
                    break
        if ll > n - i:
            raise ValueError("truncated LZ4 literals")
        if ll:
            out_extend(mv[i:i + ll])
            i += ll
        if i >= n:
            break
        if n - i < 2:
            raise ValueError("truncated LZ4 offset")
        off = blk[i] | (blk[i + 1] << 8)
        if not 0 < off <= len(out):
            raise ValueError("invalid LZ4 offset")
        i += 2
        ml = tok & 15
        if ml == 15:
            while True:
                if i == n:
                    raise ValueError("truncated LZ4 length")
                b = blk[i]
                i += 1
                ml += b
                if b != 255:
                    break
        ml += 4
        if off >= ml:
            start = len(out) - off
            out_extend(out[start:start + ml])
        else:
            chunk = bytes(out[-off:])
            q, r = divmod(ml, off)
            out_extend(chunk * q)
            if r:
                out_extend(chunk[:r])
    return bytes(out[len(prefix):])
