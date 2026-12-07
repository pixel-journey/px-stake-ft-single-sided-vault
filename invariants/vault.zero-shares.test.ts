import { describe, it } from "node:test";
import assert from "node:assert/strict";
import {
  deposit,
  emptyVault,
  hasShares,
  isEmpty,
  isZeroShares,
} from "./vault.ts";

describe("isZeroShares", () => {
  it("is true on empty and false after deposit", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(isZeroShares(empty), true);
    assert.equal(hasShares(empty), false);
    const { vault } = deposit(empty, 100n);
    assert.equal(isZeroShares(vault), false);
    assert.equal(hasShares(vault), true);
  });
});
