import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { deposit, emptyVault, hasShares, isEmpty } from "./vault.ts";

describe("hasShares", () => {
  it("is false on empty and true after first deposit", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(hasShares(empty), false);
    const { vault } = deposit(empty, 100n);
    assert.equal(hasShares(vault), true);
    assert.equal(isEmpty(vault), false);
  });
});
