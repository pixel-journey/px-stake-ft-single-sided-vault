#include <eosio/action.hpp>
#include <eosio/asset.hpp>
#include <eosio/eosio.hpp>
#include <eosio/singleton.hpp>
#include <string>
#include <tuple>

using namespace eosio;

/**
 * Educational single-sided FT staking vault for WAX / Antelope.
 *
 * Teaches:
 * - __uint128_t safe math for share-to-asset conversions without int64_t overflow
 * - Asymmetric rounding that favors the vault on both edges:
 *     * deposit:  floor(deposit * (total_shares + virtual_shares) / (total_assets + virtual_assets))
 *     * withdraw: floor(shares  * (total_assets + virtual_assets) / (total_shares + virtual_shares))
 *     * withdrawamt (exact asset out): ceil(desired * (total_shares + virtual_shares) / (total_assets + virtual_assets))
 * - Virtual-offset defense against ERC-4626-style first-depositor donation/inflation attacks
 * - Strict get_first_receiver() verification in [[eosio::on_notify("*::transfer")]]
 * - RAM hygiene: erasing zero-share rows on full withdrawal
 *
 * Educational example — not deployed on mainnet and not audited.
 */
CONTRACT px_ft_vault : public contract {
public:
    using contract::contract;

    struct [[eosio::table]] vault_state {
        name token_contract;
        symbol asset_symbol;
        uint64_t total_assets = 0;
        uint64_t total_shares = 0;
        uint64_t virtual_assets = 0;
        uint64_t virtual_shares = 0;
        bool paused = false;
    };

    struct [[eosio::table]] share_row {
        name owner;
        uint64_t shares = 0;

        uint64_t primary_key() const { return owner.value; }
    };

    using state_singleton = singleton<"state"_n, vault_state>;
    using shares_table = multi_index<"shares"_n, share_row>;

    [[eosio::action]]
    void init(
        const name& token_contract,
        const symbol& asset_symbol,
        uint64_t virtual_assets,
        uint64_t virtual_shares
    ) {
        require_auth(get_self());
        check(is_account(token_contract), "token contract does not exist");
        check(asset_symbol.is_valid(), "invalid asset symbol");

        state_singleton st(get_self(), get_self().value);
        check(!st.exists(), "vault already initialized");

        vault_state row{};
        row.token_contract = token_contract;
        row.asset_symbol = asset_symbol;
        row.virtual_assets = virtual_assets;
        row.virtual_shares = virtual_shares;
        st.set(row, get_self());
    }

    [[eosio::action]]
    void setpaused(bool paused) {
        require_auth(get_self());
        state_singleton st(get_self(), get_self().value);
        check(st.exists(), "vault not initialized");
        auto row = st.get();
        row.paused = paused;
        st.set(row, get_self());
    }

    [[eosio::on_notify("*::transfer")]]
    void on_transfer(const name& from, const name& to, const asset& quantity, const std::string& memo) {
        if (from == get_self() || to != get_self()) return;

        state_singleton st(get_self(), get_self().value);
        check(st.exists(), "vault not initialized");
        auto row = st.get();

        // Anti-spoofing: verify the actual token contract that dispatched this notification.
        check(get_first_receiver() == row.token_contract, "unexpected token contract");
        check(!row.paused, "vault is paused");
        check(quantity.symbol == row.asset_symbol, "symbol mismatch");
        check(quantity.amount > 0, "deposit must be positive");

        const uint64_t amount = static_cast<uint64_t>(quantity.amount);
        check(row.total_assets <= static_cast<uint64_t>(asset::max_amount) - amount, "total_assets overflow");

        if (memo == "donate") {
            check(row.total_shares > 0, "cannot donate to empty vault");
            row.total_assets += amount;
            st.set(row, get_self());
            return;
        }

        check(memo == "deposit", "memo must be 'deposit' or 'donate'");

        uint64_t minted = 0;
        if (row.total_shares == 0 && row.virtual_shares == 0) {
            // Raw 1:1 mode when virtual offsets are zero (matches basic TypeScript lab)
            check(row.total_assets == 0, "non-empty vault with zero shares");
            minted = amount;
        } else {
            const __uint128_t num = static_cast<__uint128_t>(amount) *
                                    (static_cast<__uint128_t>(row.total_shares) + row.virtual_shares);
            const __uint128_t den = static_cast<__uint128_t>(row.total_assets) + row.virtual_assets;
            check(den > 0, "zero denominator");
            const __uint128_t q = num / den; // floor: favors the vault
            check(q > 0, "deposit rounds to zero shares");
            check(q <= static_cast<__uint128_t>(asset::max_amount), "minted shares overflow");
            minted = static_cast<uint64_t>(q);
        }

        check(row.total_shares <= static_cast<uint64_t>(asset::max_amount) - minted, "total_shares overflow");
        row.total_assets += amount;
        row.total_shares += minted;
        st.set(row, get_self());

        shares_table tbl(get_self(), get_self().value);
        auto it = tbl.find(from.value);
        if (it == tbl.end()) {
            tbl.emplace(get_self(), [&](auto& r) {
                r.owner = from;
                r.shares = minted;
            });
        } else {
            tbl.modify(it, same_payer, [&](auto& r) {
                r.shares += minted;
            });
        }
    }

    // Redeem an exact number of shares for floor(assets).
    [[eosio::action]]
    void withdraw(const name& owner, uint64_t share_amount) {
        require_auth(owner);
        check(share_amount > 0, "share_amount must be positive");

        state_singleton st(get_self(), get_self().value);
        check(st.exists(), "vault not initialized");
        auto row = st.get();
        check(!row.paused, "vault is paused");
        check(row.total_shares >= share_amount, "insufficient total shares");

        shares_table tbl(get_self(), get_self().value);
        auto it = tbl.find(owner.value);
        check(it != tbl.end(), "no share balance");
        check(it->shares >= share_amount, "insufficient user shares");

        const __uint128_t num = static_cast<__uint128_t>(share_amount) *
                                (static_cast<__uint128_t>(row.total_assets) + row.virtual_assets);
        const __uint128_t den = static_cast<__uint128_t>(row.total_shares) + row.virtual_shares;
        check(den > 0, "zero denominator");
        const __uint128_t assets_out_128 = num / den; // floor: favors the vault
        check(assets_out_128 > 0, "withdrawal rounds to zero assets");
        check(assets_out_128 <= row.total_assets, "withdrawal exceeds vault assets");

        const uint64_t assets_out = static_cast<uint64_t>(assets_out_128);
        burn_and_send(st, row, tbl, it, owner, share_amount, assets_out);
    }

    // Withdraw an exact asset amount by burning ceil(shares) — demonstrates ceiling division.
    [[eosio::action]]
    void withdrawamt(const name& owner, const asset& desired_assets) {
        require_auth(owner);
        check(desired_assets.amount > 0, "desired_assets must be positive");

        state_singleton st(get_self(), get_self().value);
        check(st.exists(), "vault not initialized");
        auto row = st.get();
        check(!row.paused, "vault is paused");
        check(desired_assets.symbol == row.asset_symbol, "symbol mismatch");

        const uint64_t amt = static_cast<uint64_t>(desired_assets.amount);
        check(amt <= row.total_assets, "desired exceeds vault assets");
        check(row.total_shares > 0, "vault has no shares");

        const __uint128_t num = static_cast<__uint128_t>(amt) *
                                (static_cast<__uint128_t>(row.total_shares) + row.virtual_shares);
        const __uint128_t den = static_cast<__uint128_t>(row.total_assets) + row.virtual_assets;
        check(den > 0, "zero denominator");
        // Ceiling division: (num + den - 1) / den favors the vault so users cannot extract free dust.
        const __uint128_t shares_needed_128 = (num + den - 1) / den;
        check(shares_needed_128 > 0 && shares_needed_128 <= row.total_shares, "invalid burn shares");

        const uint64_t shares_needed = static_cast<uint64_t>(shares_needed_128);
        shares_table tbl(get_self(), get_self().value);
        auto it = tbl.find(owner.value);
        check(it != tbl.end(), "no share balance");
        check(it->shares >= shares_needed, "insufficient user shares");

        burn_and_send(st, row, tbl, it, owner, shares_needed, amt);
    }

private:
    void burn_and_send(
        state_singleton& st,
        vault_state& row,
        shares_table& tbl,
        shares_table::const_iterator it,
        const name& owner,
        uint64_t share_amount,
        uint64_t assets_out
    ) {
        row.total_shares -= share_amount;
        row.total_assets -= assets_out;
        st.set(row, get_self());

        if (it->shares == share_amount) {
            tbl.erase(it); // RAM hygiene: reclaim row when balance reaches zero
        } else {
            tbl.modify(it, same_payer, [&](auto& r) {
                r.shares -= share_amount;
            });
        }

        asset payout{static_cast<int64_t>(assets_out), row.asset_symbol};
        action(
            permission_level{get_self(), "active"_n},
            row.token_contract,
            "transfer"_n,
            std::make_tuple(get_self(), owner, payout, std::string("vault withdrawal"))
        ).send();
    }
};
