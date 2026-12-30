import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { assetsForBurn, exchangeRateFloor, isUnitRate, withdraw } from "./vault.ts";

describe("a floor of 1 is not an even split", () => {
  it("calls 3 assets and 2 shares a unit rate, then pays 2 and 1", () => {
    const vault = { assets: 3n, shares: 2n };
    assert.equal(exchangeRateFloor(vault), 1n);
    assert.equal(isUnitRate(vault), true);
    assert.equal(assetsForBurn(vault, 1n), 2n);
    const first = withdraw(vault, 1n);
    assert.equal(first.assetsOut, 2n);
    const second = withdraw(first.vault, 1n);
    assert.equal(second.assetsOut, 1n);
    assert.equal(first.assetsOut + second.assetsOut, 3n);
  });
});
