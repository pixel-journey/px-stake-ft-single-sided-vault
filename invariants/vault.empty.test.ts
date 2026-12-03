import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { deposit, emptyVault, exchangeRateFloor, isEmpty } from "./vault.ts";

describe("isEmpty / exchangeRateFloor", () => {
  it("empty vault is empty with floor rate 0; after deposit rate is 1", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(exchangeRateFloor(empty), 0n);
    const { vault } = deposit(empty, 100n);
    assert.equal(isEmpty(vault), false);
    assert.equal(exchangeRateFloor(vault), 1n);
  });
});
