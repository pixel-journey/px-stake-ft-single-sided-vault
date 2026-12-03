import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { deposit, emptyVault, exchangeRateFloor } from "./vault.ts";

describe("exchangeRateFloor", () => {
  it("is 1 after 1:1 first deposit, still 1 after second equal deposit", () => {
    let v = emptyVault();
    assert.equal(exchangeRateFloor(v), 0n);
    ({ vault: v } = deposit(v, 100n));
    assert.equal(exchangeRateFloor(v), 1n);
    ({ vault: v } = deposit(v, 100n));
    assert.equal(v.assets, 200n);
    assert.equal(v.shares, 200n);
    assert.equal(exchangeRateFloor(v), 1n);
  });
});
