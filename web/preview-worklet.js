// SPDX-License-Identifier: GPL-3.0-only
// The audio thread owns the firmware instance. No MIDI or hardware access.
function sameSynthStep(a, b) {
  if (a === b) return true;
  if (!a || !b) return false;
  if (a.n !== b.n || a.time !== b.time || a.flags !== b.flags || a.vel !== b.vel ||
      (a.lvl || 0) !== (b.lvl || 0) || (a.rat || 0) !== (b.rat || 0)) return false;
  const an = a.notes, bn = b.notes;
  return an[0] === bn[0] && an[1] === bn[1] && an[2] === bn[2] && an[3] === bn[3];
}
function sameDrumStep(a, b) {
  if (a === b) return true;
  if (!a || !b || a.on !== b.on) return false;
  const al = a.lvl, bl = b.lvl, ar = a.rat, br = b.rat;
  for (let l = 0; l < 16; l++) if (al[l] !== bl[l] || ar[l] !== br[l]) return false;
  return true;
}
function sameLocks(a, b) {
  if (a === b) return true;
  if (!a || !b || a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) {
    const x = a[i], y = b[i];
    if (x.step !== y.step || x.param !== y.param || x.value !== y.value) return false;
  }
  return true;
}
function sameBytes(a, b) {
  if (a === b) return true;
  if (!a || !b || a.length !== b.length) return false;
  for (let i = 0; i < a.length; i++) if (a[i] !== b[i]) return false;
  return true;
}

export class FirmwareAudio {
  constructor(module) {
    const imports = WebAssembly.Module.imports(module);
    if (imports.length) throw new Error(`Unexpected DSP imports: ${imports.map((x) => x.name).join(', ')}`);
    this.w = new WebAssembly.Instance(module, {}).exports;
    this.w._initialize?.();
    this.w.preview_init();
    this.bytes = new Uint8Array(this.w.memory.buffer);
    this.transfer = this.w.preview_buffer();
    this.frames = this.w.preview_frames();
    this.audio = new Float32Array(this.w.memory.buffer, this.w.preview_render(), this.frames * 2);
    this.stepBuf = new Uint8Array(12);
    this.locksBuf = new Uint8Array(96);
    this.previous = null;
    this.position = this.frames;
  }
  write(data) { this.bytes.set(data, this.transfer); }
  transport() {
    const w = this.w;
    return { positions: [w.preview_position(0), w.preview_position(1), w.preview_position(2), w.preview_position(3)] };
  }
  sync(state) {
    const old = this.previous, w = this.w, stepBuf = this.stepBuf, locksBuf = this.locksBuf;
    const g = state.g, oldG = old?.g;
    for (let i = 0; i < g.length; i++) {
      if (!oldG || g[i] !== oldG[i]) w.preview_global(i, g[i]);
    }
    w.preview_select(state.sel, state.solo);
    for (let k = 0; k < state.tracks.length; k++) {
      const t = state.tracks[k], before = old?.tracks[k];
      const changedSound = !before || t.engine !== before.engine || t.preset !== before.preset;
      if (changedSound) w.preview_track(k, t.engine, t.preset);
      const p = t.p, bp = before?.p;
      for (let i = 0; i < p.length; i++) {
        if (changedSound || p[i] !== bp[i]) w.preview_param(k, i, p[i]);
      }
      const nSteps = t.step.length;
      for (let i = 0; i < nSteps; i++) {
        const s = k === 3 ? t.dstep[i] : t.step[i];
        const micro = t.micro[i];
        const fill = (t.fill[i >> 2] >> ((i & 3) * 2)) & 3;
        if (before) {
          const bs = k === 3 ? before.dstep[i] : before.step[i];
          const bfill = (before.fill[i >> 2] >> ((i & 3) * 2)) & 3;
          if (micro === before.micro[i] && fill === bfill &&
              (k === 3 ? sameDrumStep(s, bs) : sameSynthStep(s, bs))) continue;
        }
        if (k === 3) {
          stepBuf[0] = s.on & 255; stepBuf[1] = s.on >> 8;
          stepBuf.fill(0, 2, 10);
          for (let l = 0; l < 16; l++) {
            stepBuf[2 + (l >> 2)] |= (s.lvl[l] & 3) << ((l & 3) * 2);
            stepBuf[6 + (l >> 2)] |= (s.rat[l] & 3) << ((l & 3) * 2);
          }
        } else {
          const notes = s.notes;
          stepBuf[0] = notes[0]; stepBuf[1] = notes[1]; stepBuf[2] = notes[2]; stepBuf[3] = notes[3];
          stepBuf[4] = s.n; stepBuf[5] = s.time; stepBuf[6] = s.flags; stepBuf[7] = s.vel;
          stepBuf[8] = s.lvl || 0; stepBuf[9] = s.rat || 0;
        }
        stepBuf[10] = micro; stepBuf[11] = fill;
        this.write(stepBuf); w.preview_step(k, i);
      }
      if (!before || !sameLocks(t.locks, before.locks)) {
        const nLocks = Math.min(t.locks.length, 24);
        locksBuf.fill(0, nLocks * 4);
        for (let i = 0; i < nLocks; i++) {
          const l = t.locks[i], o = i * 4;
          locksBuf[o] = l.step; locksBuf[o + 1] = l.param;
          locksBuf[o + 2] = l.value & 255; locksBuf[o + 3] = (l.value >> 8) & 255;
        }
        this.write(locksBuf); w.preview_locks(k, t.locks.length);
      }
      if (k < 3 && (changedSound || t.p[70] !== before.p[70] || !sameBytes(t.fm6, before.fm6))) {
        this.write(t.fm6); w.preview_fm6(k);
      }
    }
    if (state.samples) for (let k = 0; k < state.samples.length; k++) { this.write(state.samples[k]); w.preview_sample(k); }
    if (state.kits) for (let k = 0; k < state.kits.length; k++) {
      if (sameBytes(state.kits[k], old?.kits?.[k])) continue;
      this.write(state.kits[k]); w.preview_kit(k);
    }
    this.previous = state;
  }
  render(left, right) {
    const audio = this.audio, frames = this.frames, w = this.w, n = left.length;
    let pos = this.position, i = 0;
    while (i < n) {
      if (pos >= frames) { w.preview_render(); pos = 0; }
      const take = Math.min(n - i, frames - pos);
      for (let j = 0; j < take; j++, i++, pos++) {
        const idx = pos * 2;
        left[i] = audio[idx]; right[i] = audio[idx + 1];
      }
    }
    this.position = pos;
  }
}

// Guard permits the exact same adapter to be tested with Node, without Web Audio.
if (typeof registerProcessor === 'function') {
  class SloopProcessor extends AudioWorkletProcessor {
    constructor(options) {
      super();
      this.dsp = new FirmwareAudio(options.processorOptions.module);
      this.meterFrames = 0;
      this.peak = 0;
      this.p0 = -2; this.p1 = -2; this.p2 = -2; this.p3 = -2;
      this.port.onmessage = ({ data }) => {
        try {
          if (data.type === 'state') this.dsp.sync(data.state);
          else if (data.type === 'note') this.dsp.w.preview_note(data.track, data.note, data.on ? 1 : 0);
          else if (data.type === 'play') this.dsp.w.preview_play(data.on ? 1 : 0);
          else if (data.type === 'panic') this.dsp.w.preview_panic();
          else if (data.type === 'hit') this.dsp.w.preview_hit(data.kit, data.lane, data.velocity);
        } catch (error) { this.port.postMessage({ error: error.message }); }
      };
    }
    process(_inputs, outputs) {
      const left = outputs[0][0], right = outputs[0][1], n = left.length;
      this.dsp.render(left, right);
      let peak = this.peak;
      for (let i = 0; i < n; i++) {
        const al = Math.abs(left[i]), ar = Math.abs(right[i]);
        if (al > peak) peak = al;
        if (ar > peak) peak = ar;
      }
      this.peak = peak;
      this.meterFrames += n;
      const w = this.dsp.w;
      const p0 = w.preview_position(0), p1 = w.preview_position(1);
      const p2 = w.preview_position(2), p3 = w.preview_position(3);
      const transportChanged = p0 !== this.p0 || p1 !== this.p1 || p2 !== this.p2 || p3 !== this.p3;
      const meterDue = this.meterFrames >= 4096;
      if (transportChanged || meterDue) {
        const message = {};
        if (transportChanged) {
          this.p0 = p0; this.p1 = p1; this.p2 = p2; this.p3 = p3;
          message.transport = { positions: [p0, p1, p2, p3] };
        }
        if (meterDue) {
          message.peak = this.peak;
          this.meterFrames = 0; this.peak = 0;
        }
        this.port.postMessage(message);
      }
      return true;
    }
  }
  registerProcessor('sloop-preview', SloopProcessor);
}
