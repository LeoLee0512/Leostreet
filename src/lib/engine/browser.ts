import { attachEngine, engineHooks } from "./hooks.ts";
import { engineFromBytes } from "./load.ts";

const WASM_URL = "/engine/leostreet.wasm";

let pending: Promise<boolean> | null = null;

/** Load the C++ engine once. Safe to call from the browser only. */
export function preloadEngine(): Promise<boolean> {
  if (engineHooks()) return Promise.resolve(true);
  if (typeof fetch !== "function") return Promise.resolve(false);
  if (!pending) {
    pending = (async () => {
      try {
        const res = await fetch(WASM_URL);
        if (!res.ok) return false;
        const loaded = await engineFromBytes(await res.arrayBuffer());
        if (!loaded) return false;
        attachEngine(loaded.hooks);
        return true;
      } catch {
        return false;
      }
    })();
  }
  return pending;
}
