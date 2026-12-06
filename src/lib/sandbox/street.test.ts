import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { createGame } from "./sim.ts";
import { streetBeat, streetMood, streetOnRate } from "./street.ts";

describe("Lion Street", () => {
  it("says the same thing twice for the same week", () => {
    const a = streetBeat(createGame("lion", 1));
    const b = streetBeat(createGame("lion", 1));
    assert.deepEqual(a, b);
    assert.equal(a.mood, "ordinary");
    assert.match(a.line.zh, /号外/);
  });

  it("changes speaker across the first month", () => {
    const lines = [0, 1, 2, 3].map((week) => {
      const g = createGame("lion", 1);
      g.week = week;
      return streetBeat(g).line.zh;
    });
    assert.equal(new Set(lines).size, 4);
  });

  it("names the queue when the banks are sick", () => {
    const g = createGame("lion", 1);
    g.week = 8;
    g.countries.lion.bank = 0.3;
    assert.equal(streetMood(g), "panic");
    assert.match(streetBeat(g).line.zh, /队|存折|号外|付钱|舱单/);
  });

  it("talks about houses when the froth is up and the banks are not", () => {
    const g = createGame("lion", 1);
    g.week = 9;
    g.countries.lion.bubble = 0.8;
    g.countries.lion.bank = 0.9;
    g.approval = 60;
    assert.equal(streetMood(g), "froth");
    assert.match(streetBeat(g).line.zh, /房|涨|稳赚|跟风|笑/);
  });

  it("keeps a first-year score and drops it after the year", () => {
    const early = createGame("velden", 1);
    early.week = 10;
    const beat = streetBeat(early);
    assert.ok(beat.year);
    assert.equal(beat.yearMark?.zh, "眼下这两件还按得住。");
    early.countries.velden.pi = 12;
    assert.equal(streetBeat(early).yearMark?.zh, "眼下已经有一件在松。");
    early.week = 52;
    assert.equal(streetBeat(early).year, null);
  });

  it("answers a hike and a cut in opposite directions", () => {
    assert.match(streetOnRate(0.5).zh, /贵/);
    assert.match(streetOnRate(0.25).zh, /贵了一点/);
    assert.match(streetOnRate(-0.5).zh, /落下/);
    assert.match(streetOnRate(-0.25).zh, /便宜/);
  });
});
