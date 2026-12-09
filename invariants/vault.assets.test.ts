import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { deposit, emptyVault, hasAssets, isEmpty } from "./vault.ts";

describe("hasAssets", () => {
  it("is false on empty and true after deposit", () => {
    const empty = emptyVault();
    assert.equal(isEmpty(empty), true);
    assert.equal(hasAssets(empty), false);
    const after = deposit(empty, 100n);
    assert.equal(hasAssets(after.vault), true);
  });
});
