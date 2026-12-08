import { type EngineHooks } from "./hooks.ts";

const SNAP_BYTES = 104;

interface WasiBox {
  memory: WebAssembly.Memory | null;
}

interface EngineExports {
  memory: WebAssembly.Memory;
  _initialize: () => void;
  malloc: (size: number) => number;
  free: (ptr: number) => void;
  ls_rng_next: (state: number) => number;
  ls_sandbox_frame_ms: (elapsed: number, perWeek: number, hidden: number) => number;
  ls_resume_catchup_seconds: (savedAt: number, now: number, paused: number) => number;
  ls_fx_sell: (fx: number) => number;
  ls_sandbox_preview: (player: number, seed: number, weeks: number, out: number) => number;
}

export interface WeekSnap {
  week: number;
  rng: number;
  rate: number;
  pi: number;
  fx: number;
  u: number;
  gap: number;
  trust: number;
  loss: number;
  points: number;
  approval: number;
  eventIndex: number;
  bank: number;
  reserves: number;
}

export interface LoadedEngine {
  hooks: EngineHooks;
  preview(player: number, seed: number, weeks: number): WeekSnap | null;
}

function wasi(box: WasiBox): WebAssembly.Imports {
  const view = () => new DataView(box.memory!.buffer);
  return {
    wasi_snapshot_preview1: {
      fd_close: () => 0,
      fd_seek: (fd: number, offsetLow: number, offsetHigh: number, whence: number, newOffset: number) => {
        void fd;
        void offsetLow;
        void offsetHigh;
        void whence;
        if (!box.memory) return 8;
        view().setBigUint64(newOffset, 0n, true);
        return 0;
      },
      fd_write: (fd: number, iovs: number, iovsLen: number, nwritten: number) => {
        void fd;
        if (!box.memory) return 8;
        const data = view();
        let written = 0;
        for (let i = 0; i < iovsLen; i++) {
          written += data.getUint32(iovs + i * 8 + 4, true);
        }
        data.setUint32(nwritten, written, true);
        return 0;
      },
    },
  };
}

function readSnap(memory: WebAssembly.Memory, ptr: number): WeekSnap {
  const data = new DataView(memory.buffer);
  return {
    week: data.getInt32(ptr, true),
    rng: data.getUint32(ptr + 4, true),
    rate: data.getFloat64(ptr + 8, true),
    pi: data.getFloat64(ptr + 16, true),
    fx: data.getFloat64(ptr + 24, true),
    u: data.getFloat64(ptr + 32, true),
    gap: data.getFloat64(ptr + 40, true),
    trust: data.getFloat64(ptr + 48, true),
    loss: data.getFloat64(ptr + 56, true),
    points: data.getFloat64(ptr + 64, true),
    approval: data.getFloat64(ptr + 72, true),
    eventIndex: data.getInt32(ptr + 80, true),
    bank: data.getFloat64(ptr + 88, true),
    reserves: data.getFloat64(ptr + 96, true),
  };
}

/**
 * Instantiate the reactor module. Returns null when the bytes are not the
 * engine, or when the lion / seed 1 / week 3 snapshot does not match the
 * value pinned by native/tests/engine_test.cpp. A failed check must not
 * drive the clock.
 */
export async function engineFromBytes(bytes: BufferSource): Promise<LoadedEngine | null> {
  const box: WasiBox = { memory: null };
  let instance: WebAssembly.Instance;
  try {
    const compiled = await WebAssembly.instantiate(bytes, wasi(box));
    instance = compiled.instance;
  } catch {
    return null;
  }
  const exp = instance.exports as unknown as EngineExports;
  if (typeof exp._initialize !== "function" || typeof exp.malloc !== "function" || !exp.memory) return null;
  box.memory = exp.memory;
  try {
    exp._initialize();
  } catch {
    return null;
  }

  const hooks: EngineHooks = {
    frameMs: (elapsedMs, perWeekMs, hidden) => exp.ls_sandbox_frame_ms(elapsedMs, perWeekMs, hidden ? 1 : 0),
    resumeSeconds: (savedAt, now, paused) => exp.ls_resume_catchup_seconds(savedAt, now, paused ? 1 : 0),
    fxSell: (fx) => {
      const ptr = exp.malloc(8);
      try {
        new DataView(exp.memory.buffer).setFloat64(ptr, fx, true);
        const rc = exp.ls_fx_sell(ptr);
        const next = new DataView(exp.memory.buffer).getFloat64(ptr, true);
        return { fx: next, refused: rc !== 0 };
      } finally {
        exp.free(ptr);
      }
    },
  };

  const preview = (player: number, seed: number, weeks: number): WeekSnap | null => {
    const ptr = exp.malloc(SNAP_BYTES);
    try {
      const rc = exp.ls_sandbox_preview(player, seed >>> 0, weeks, ptr);
      if (rc !== 0) return null;
      return readSnap(exp.memory, ptr);
    } finally {
      exp.free(ptr);
    }
  };

  const opened = preview(1, 1, 3);
  if (!opened || opened.week !== 3 || Math.abs(opened.pi - 3.400765876484547) > 1e-9) return null;
  if (Math.abs(hooks.frameMs(40, 1000, false) - 40) > 1e-9) return null;
  if (hooks.frameMs(10000, 1000, true) !== 0) return null;
  return { hooks, preview };
}
