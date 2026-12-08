/**
 * Live calls into the C++ engine. Absent until the wasm module has loaded
 * and checked itself; the TypeScript formulas stay in place for tests and
 * for a browser that never receives the module.
 */
export interface EngineHooks {
  frameMs(elapsedMs: number, perWeekMs: number, hidden: boolean): number;
  resumeSeconds(savedAt: number, now: number, paused: boolean): number;
  fxSell(fx: number): { fx: number; refused: boolean };
}

let hooks: EngineHooks | null = null;

export function attachEngine(next: EngineHooks): void {
  hooks = next;
}

export function detachEngine(): void {
  hooks = null;
}

export function engineHooks(): EngineHooks | null {
  return hooks;
}
