# Single-sided FT vault (floor mint, ceiling burn)

Educational share math for a one-asset vault. First deposit is 1:1; later deposits **floor** shares; burns **ceil** assets. First-depositor donation is demonstrated and zero-mint refused — not fully defended.

`3` assets and `2` shares report a unit floor of `1`. The first share still burns for `2` and the second for `1`. [UNIT-IS-NOT-EVEN.md](UNIT-IS-NOT-EVEN.md).

| Doc | Role |
| --- | --- |
| [EDUCATION.md](EDUCATION.md) | Beginner → masterclass |
| [WORKED-EXAMPLES.md](WORKED-EXAMPLES.md) | 1000 / 66 / 334 tables |
| [TIPS.md](TIPS.md) | Rounding and product choices |
| [SECURITY.md](SECURITY.md) | Closed vs inflation gap |
| [SOURCES.md](SOURCES.md) | Token + related stake labs |

```bash
npm test
```

MIT — Pixel Journey


## C++ Smart Contract (`contracts/src/px_ft_vault.cpp`)

This repository now includes a compiling Antelope / WAX C++17 contract (`px_ft_vault`) built deterministically in CI via `waxteam/cdt:v5.0.3wax02-v4.1.0`.

- **Status**: Educational example — not deployed on WAX mainnet and not audited.

### Actions & Math Invariants

- `init(token_contract, asset_symbol, virtual_assets, virtual_shares)`: Initializes the vault singleton. Non-zero `virtual_assets` / `virtual_shares` (e.g. `1000` / `1000`) demonstrate the virtual-offset mitigation against first-depositor donation/inflation attacks.
- `on_transfer` (`[[eosio::on_notify("*::transfer")]]`): Verifies `get_first_receiver() == state.token_contract`. Memo `deposit` mints `floor(amount * (S + vS) / (A + vA))` using `__uint128_t` and rejects zero-share deposits. Memo `donate` credits yield without minting shares.
- `withdraw(owner, share_amount)`: Burns exact shares and pays `floor(shares * (A + vA) / (S + vS))`. Erases the user's RAM row when their share balance hits zero.
- `withdrawamt(owner, desired_assets)`: Pays exact assets by burning `ceil(desired * (S + vS) / (A + vA))` using `(num + den - 1) / den`, ensuring rounding never leaks value out of the vault.

### Common Misconceptions

- **"64-bit integer multiplication is enough for WAX tokens."** False. An 8-decimal token balance of `10,000,000.00000000` is `10^15` base units; multiplying two `10^15` values gives `10^30`, which overflows `uint64_t` (`~1.84 * 10^19`). Always widen to `__uint128_t` before multiplying.
- **"Refusing zero-share mints completely stops first-depositor inflation."** False. A donor can still force massive truncation loss on the second depositor unless virtual shares/assets or dead initial shares are used.

### Security & Risks

- **Fake token spoofing**: Never omit `check(get_first_receiver() == row.token_contract, ...)` on a wildcard `*::transfer` handler.
- **RAM accounting**: In this educational contract, the contract pays RAM for `shares` rows so deposits work in a single transfer; production vaults should pair this with an explicit `open` action or minimum-deposit guard against dust-account RAM exhaustion.

### Read More

- [WAX Developer Docs — Smart Contracts](https://docs.wax.io/build/dapp-development/smart-contract-quickstart/)
- [Antelope CDT Reference](https://docs.antelope.io/)
