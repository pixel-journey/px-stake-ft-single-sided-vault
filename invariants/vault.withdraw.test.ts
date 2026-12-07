import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { canWithdraw, deposit, emptyVault, hasShares, isEmpty } from "./vault.ts";

describe("canWithdraw", () => {
  it("is false on emptyVault and true after a deposit", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(canWithdraw(empty, 1n), false);
    const { vault } = deposit(empty, 100n);
    assert.equal(hasShares(vault), true);
    assert.equal(canWithdraw(vault, 50n), true);
    assert.equal(canWithdraw(vault, 101n), false);
  });
});
