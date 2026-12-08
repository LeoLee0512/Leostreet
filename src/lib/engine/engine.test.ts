import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { fileURLToPath } from "node:url";
import { act, createGame, sandboxFrameMs } from "../sandbox/sim.ts";
import { resumeCatchUpSeconds } from "../story/realtime.ts";
import { attachEngine, detachEngine, engineHooks } from "./hooks.ts";
import { engineFromBytes } from "./load.ts";

const wasmPath = fileURLToPath(new URL("../../../public/engine/leostreet.wasm", import.meta.url));

test("the wasm engine matches the native pins and drives the live clock", async () => {
  const loaded = await engineFromBytes(readFileSync(wasmPath));
  assert.ok(loaded);

  const week3 = loaded.preview(1, 1, 3);
  assert.ok(week3);
  assert.equal(week3.rng, 1752472017);
  assert.equal(week3.rate, 2.5);
  assert.ok(Math.abs(week3.fx - 98.91492314863834) < 1e-9);
  assert.ok(Math.abs(week3.loss - 6.377884625944159) < 1e-9);

  const week80 = loaded.preview(1, 1, 80);
  assert.ok(week80);
  assert.equal(week80.rng, 2857627736);
  assert.ok(Math.abs(week80.pi - 4.320793737535935) < 1e-9);
  assert.ok(Math.abs(week80.fx - 82.08637218028942) < 1e-9);
  assert.ok(Math.abs(week80.loss - 296.43715586194804) < 1e-9);

  let fx = 30;
  const want = [28.4, 26.8, 25.2, 23.6, 22.0, 20.4, 20.0];
  for (const next of want) {
    const sold = loaded.hooks.fxSell(fx);
    assert.equal(sold.refused, false);
    assert.ok(Math.abs(sold.fx - next) < 1e-9);
    fx = sold.fx;
  }
  assert.equal(loaded.hooks.fxSell(fx).refused, true);

  assert.equal(loaded.hooks.resumeSeconds(1000, 1000 + 60 * 60_000, false), 15 * 60);
  assert.equal(loaded.hooks.resumeSeconds(1000, 6000, true), 0);

  attachEngine(loaded.hooks);
  try {
    assert.equal(sandboxFrameMs(10_000, 1000, true), 0);
    assert.equal(sandboxFrameMs(40, 1000, false), 40);
    assert.equal(resumeCatchUpSeconds(1000, 6000, false), 5);
    const game = createGame("lion", 1);
    const opened = game.countries.lion.fx;
    const sold = act(game, { type: "intervene", side: "sell" });
    assert.equal(sold.ok, true);
    assert.ok(Math.abs(sold.game.countries.lion.fx - (opened - 1.6)) < 1e-9);
    assert.equal(sold.game.countries.lion.reserves, game.countries.lion.reserves + 1);
  } finally {
    detachEngine();
  }
  assert.equal(engineHooks(), null);
});
