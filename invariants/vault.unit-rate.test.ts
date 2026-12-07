import { describe, it } from "node:test";
import assert from "node:assert/strict";
import {
  deposit,
  emptyVault,
  exchangeRateFloor,
  isEmpty,
  isUnitRate,
} from "./vault.ts";

describe("isUnitRate", () => {
  it("is true after a 1:1 first deposit", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(isUnitRate(empty), false);
    const { vault } = deposit(empty, 100n);
    assert.equal(exchangeRateFloor(vault), 1n);
    assert.equal(isUnitRate(vault), true);
  });
});
