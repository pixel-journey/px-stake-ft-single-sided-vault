# AI handoff — single-sided FT vault

## Agent tooling

```bash
git clone https://github.com/wharfkit/skill.git ~/.claude/skills/wharfkit
```

| Source | Role |
| --- | --- |
| [eosio.token](https://github.com/eosio/eosio.contracts) | Underlying custody transfers |
| [masterchef](https://github.com/pixel-journey/px-stake-nft-custodial-masterchef) | Different product (acc-per-share) |
| [token ledger](https://github.com/pixel-journey/px-token-balance-ledger) | Conservation under a token |

## Non-negotiables

1. **Floor on mint**, **ceil on burn** (1 of 3 shares of 1000 assets → **334** out).
2. There is **no** single WAX vault standard — this is teaching share math.
3. This lab has **no** `on_notify` and **no** per-account share ledger in the pure model.
4. First-depositor inflation is **demonstrated**, not fully defended (see SECURITY.md).
5. Share math ports; the token contract, symbol, and precision do not. **PXJ is always 8** when this vault is wired to PXJ.
6. No wasm, no live pool.

## Prompt seeds

- "Deposit then burn 1 of 3 shares when assets are 1000 — ceil result?"
- "Explain why floor-in / ceil-out favors the pool on the way in."
- "Show the first-depositor donation case without claiming it is fixed."
- "Do not merge this with MasterChef acc-per-share."

## Do not

- Claim production-ready inflation defense.
- Invent on_notify in a pure-math upgrade.
- Conflate with non-custodial NFT scanner.
