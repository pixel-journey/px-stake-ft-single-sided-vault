import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { burnSpread } from "./vault.ts";

describe("burnSpread", () => {
  it("assets 100 shares 3 burn 1 is floor 33 ceil 34 gap 1", () => {
    const row = burnSpread({ assets: 100n, shares: 3n }, 1n);
    assert.deepEqual(row, { floorOut: 33n, ceilOut: 34n, gap: 1n });
  });
});
