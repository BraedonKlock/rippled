#include <xrpl/basics/Number.h>
#include <xrpl/ledger/helpers/DirectoryHelpers.h>
#include <xrpl/protocol/Asset.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/Issue.h>
#include <xrpl/protocol/MPTIssue.h>
#include <xrpl/protocol/SField.h>
#include <xrpl/protocol/STAmount.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STArray.h>
#include <xrpl/protocol/STNumber.h>
#include <xrpl/protocol/STObject.h>
#include <xrpl/protocol/TER.h>
#include <xrpl/protocol/TxFlags.h>
#include <xrpl/protocol/TxFormats.h>
#include <xrpl/protocol/UintTypes.h>
#include <xrpl/protocol/XRPAmount.h>
#include <xrpl/protocol_autogen/transactions/AccountDelete.h>
#include <xrpl/protocol_autogen/transactions/AccountSet.h>
#include <xrpl/protocol_autogen/transactions/DelegateSet.h>
#include <xrpl/protocol_autogen/transactions/MPTokenAuthorize.h>
#include <xrpl/protocol_autogen/transactions/MPTokenIssuanceCreate.h>
#include <xrpl/protocol_autogen/transactions/Payment.h>
#include <xrpl/protocol_autogen/transactions/SpendingLimitDelete.h>
#include <xrpl/protocol_autogen/transactions/SpendingLimitSet.h>
#include <xrpl/protocol_autogen/transactions/TrustSet.h>
#include <xrpl/protocol_autogen/transactions/VaultCreate.h>

#include <gtest/gtest.h>
#include <helpers/Account.h>
#include <helpers/IOU.h>
#include <helpers/TxTest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

namespace xrpl::test {

//------------------------------------------------------------------------------
// SpendingLimitSet: basics
//------------------------------------------------------------------------------

TEST(SpendingLimitSet, amendment_disabled)
{
    TxTest env{allFeatures() - featureSpendingLimits};
    ASSERT_FALSE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // without the amendment the transaction is rejected
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()}),
               alice)
            .ter,
        temDISABLED);
}

TEST(SpendingLimitSet, create_account_level)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    // alice limits her own xrp payments with all three restrictions
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()})
                   .setSpendingMaximum(Number{XRP(100).drops()})
                   .setMaxTransactions(5),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // the entry has the fields from the transaction
    auto const sle =
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT));
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getAccountID(sfOwner), alice.id());
    EXPECT_FALSE(sle->isFieldPresent(sfAuthorize));
    EXPECT_EQ(sle->getFieldU16(sfLimitedTransactionType), ttPAYMENT);
    EXPECT_EQ((*sle)[sfAsset], Asset{xrpIssue()});
    EXPECT_EQ((*sle)[sfTransactionSpendMax], Number{XRP(10).drops()});
    EXPECT_EQ((*sle)[sfSpendingMaximum], Number{XRP(100).drops()});
    EXPECT_EQ(sle->getFieldU32(sfMaxTransactions), 5);

    // usage starts at zero
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{0});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);

    // the entry counts toward alice's reserve
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount + 1);
}

// also covers: a limit for carol can be created before any DelegateSet
TEST(SpendingLimitSet, create_delegate_specific)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));

    // alice limits carol's xrp payments, carol has no permission yet
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(3),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // the entry is under the delegate-specific key and records carol
    auto const sle = env.getOpenLedger().read(
        keylet::spendingLimit(alice, carol, Asset{xrpIssue()}, ttPAYMENT));
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getAccountID(sfOwner), alice.id());
    EXPECT_EQ(sle->getAccountID(sfAuthorize), carol.id());
    EXPECT_EQ(sle->getFieldU32(sfMaxTransactions), 3);

    // no total cap, so no total is tracked
    EXPECT_FALSE(sle->isFieldPresent(sfSpendingMaximum));
    EXPECT_FALSE(sle->isFieldPresent(sfSpendingTotal));

    // the account-level key was not used
    EXPECT_EQ(
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT)),
        nullptr);
}

TEST(SpendingLimitSet, replace)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    auto const key = keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT);

    // first grant with all three restrictions
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()})
                   .setSpendingMaximum(Number{XRP(100).drops()})
                   .setMaxTransactions(5),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    // use some of the limit
    EXPECT_EQ(
        env.submit(transactions::PaymentBuilder{alice, bob, STAmount{XRP(5)}}, alice).ter,
        tesSUCCESS);
    env.close();

    {
        auto const sle = env.getOpenLedger().read(key);
        ASSERT_NE(sle, nullptr);
        EXPECT_EQ((*sle)[sfSpendingTotal], Number{XRP(5).drops()});
        EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);
    }

    // second grant with only MaxTransactions
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(3),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    auto const sle = env.getOpenLedger().read(key);
    ASSERT_NE(sle, nullptr);

    // restrictions missing from the second grant are removed
    EXPECT_FALSE(sle->isFieldPresent(sfTransactionSpendMax));
    EXPECT_FALSE(sle->isFieldPresent(sfSpendingMaximum));
    EXPECT_EQ(sle->getFieldU32(sfMaxTransactions), 3);

    // usage starts over
    EXPECT_FALSE(sle->isFieldPresent(sfSpendingTotal));
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);

    // still one entry
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount);
}

TEST(SpendingLimitSet, separate_keys_separate_entries)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    Account const carol("carol");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));
    env.createAccount(gw, XRP(10000));

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    // account-level xrp limit
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);

    // account-level usd limit
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setMaxTransactions(2),
               alice)
            .ter,
        tesSUCCESS);

    // xrp limit for carol
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(3),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // three entries, none overwritten
    auto const xrpLimit =
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT));
    auto const usdLimit =
        env.getOpenLedger().read(keylet::spendingLimit(alice, usd.asset(), ttPAYMENT));
    auto const carolLimit = env.getOpenLedger().read(
        keylet::spendingLimit(alice, carol, Asset{xrpIssue()}, ttPAYMENT));
    ASSERT_NE(xrpLimit, nullptr);
    ASSERT_NE(usdLimit, nullptr);
    ASSERT_NE(carolLimit, nullptr);
    EXPECT_EQ(xrpLimit->getFieldU32(sfMaxTransactions), 1);
    EXPECT_EQ(usdLimit->getFieldU32(sfMaxTransactions), 2);
    EXPECT_EQ(carolLimit->getFieldU32(sfMaxTransactions), 3);

    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount + 3);
}

//------------------------------------------------------------------------------
// SpendingLimitSet: preflight errors
//------------------------------------------------------------------------------

TEST(SpendingLimitSet, no_restriction)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // no TransactionSpendMax, SpendingMaximum or MaxTransactions
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}, alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, type_not_limitable)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // OfferCreate is not on the limitable list
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttOFFER_CREATE, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, transaction_spend_max_not_positive)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // zero
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{0}),
               alice)
            .ter,
        temMALFORMED);

    // negative
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{-1}),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, spending_maximum_not_positive)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // zero
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{0}),
               alice)
            .ter,
        temMALFORMED);

    // negative
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{-1}),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, max_transactions_zero)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(0),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, cap_too_precise)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // 10.5 drops: xrp has no fraction of a drop
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{105, -1}),
               alice)
            .ter,
        temMALFORMED);

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{105, -1}),
               alice)
            .ter,
        temMALFORMED);

    // 1.5 units: an mpt has whole units only
    // preflight runs before preclaim, so the issuance doesn't need to exist
    Asset const mpt{MPTIssue{makeMptID(1, alice)}};
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, mpt}.setTransactionSpendMax(
                   Number{15, -1}),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, cap_out_of_range)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // 10^30 drops is far more xrp than exists
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{1, 30}),
               alice)
            .ter,
        temMALFORMED);

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{1, 30}),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, authorize_self)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // alice can't be her own delegate
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(alice)
                   .setMaxTransactions(1),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitSet, bad_asset)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // the reserved "bad" currency code
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{
                   alice, ttPAYMENT, Asset{Issue{badCurrency(), alice.id()}}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        temBAD_CURRENCY);
}

//------------------------------------------------------------------------------
// SpendingLimitSet: preclaim errors
//------------------------------------------------------------------------------

TEST(SpendingLimitSet, authorize_missing)
{
    TxTest env;
    Account const alice("alice");
    Account const zed("zed");  // never funded
    env.createAccount(alice, XRP(10000));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(zed)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tecNO_TARGET);
}

TEST(SpendingLimitSet, authorize_pseudo_account)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // a vault gets its own pseudo-account
    auto const result =
        env.submit(transactions::VaultCreateBuilder{alice, Asset{xrpIssue()}}, alice);
    ASSERT_EQ(result.ter, tesSUCCESS);
    env.close();

    auto const vault = env.getOpenLedger().read(keylet::vault(alice, result.tx->getSeqProxy()));
    ASSERT_NE(vault, nullptr);
    AccountID const pseudo = vault->getAccountID(sfAccount);

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(pseudo)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tecPSEUDO_ACCOUNT);
}

TEST(SpendingLimitSet, iou_issuer_missing)
{
    TxTest env;
    Account const alice("alice");
    Account const zed("zed");  // never funded
    IOU const usd("USD", zed);
    env.createAccount(alice, XRP(10000));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tecNO_ISSUER);
}

TEST(SpendingLimitSet, mpt_issuance_missing)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // nobody created this issuance
    Asset const mpt{MPTIssue{makeMptID(1, alice)}};
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, mpt}.setMaxTransactions(1),
               alice)
            .ter,
        tecOBJECT_NOT_FOUND);
}

//------------------------------------------------------------------------------
// SpendingLimitSet: allowed edge cases
//------------------------------------------------------------------------------

TEST(SpendingLimitSet, asset_not_held)
{
    TxTest env;
    Account const alice("alice");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    env.createAccount(alice, XRP(10000));
    env.createAccount(gw, XRP(10000));

    // usd exists, alice has no trust line for it
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setTransactionSpendMax(Number{100}),
               alice)
            .ter,
        tesSUCCESS);
}

//------------------------------------------------------------------------------
// SpendingLimitSet: reserve and delegation
//------------------------------------------------------------------------------

// test ledger reserve: 10 xrp per account + 2 xrp per owned object
TEST(SpendingLimitSet, insufficient_reserve)
{
    TxTest env;
    Account const alice("alice");

    // one drop short of the reserve for one object
    env.createAccount(alice, XRP(12) - XRPAmount{1});

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tecINSUFFICIENT_RESERVE);

    EXPECT_EQ(
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT)),
        nullptr);
}

TEST(SpendingLimitSet, replace_at_reserve)
{
    TxTest env;
    Account const alice("alice");

    // exactly the reserve for one object
    env.createAccount(alice, XRP(12));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // the fee took alice below the reserve, but a replace needs no new reserve
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(2),
               alice)
            .ter,
        tesSUCCESS);
}

TEST(SpendingLimitSet, not_delegable)
{
    TxTest env;
    Account const alice("alice");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));

    // carol tries to set a limit for alice
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1)
                   .setDelegate(carol),
               carol)
            .ter,
        temINVALID);
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce
//------------------------------------------------------------------------------

TEST(SpendingLimitEnforce, xrp_transaction_spend_max)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.close();

    // alice limits her own xrp
    EXPECT_EQ(
        env.submit(
            transactions::SpendingLimitSetBuilder {
                alice, ttPAYMENT, Asset{xrpIssue()}}.setTransactionSpendMax(Number{XRP(10).drops()}), alice).ter, tesSUCCESS);
                env.close();

    // spending limit object exists
    EXPECT_NE(
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT)), nullptr);

    // 5 xrp is under limit
    EXPECT_EQ(
        env.submit(
            transactions::PaymentBuilder {
            alice, bob, STAmount{XRP(5)}}, alice).ter, tesSUCCESS);
        env.close();

    // the payment was counted
    auto const sle =
        env.getOpenLedger().read(keylet::spendingLimit(alice, Asset{xrpIssue()}, ttPAYMENT));
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);

    // 20 xrp is over limit
    EXPECT_EQ(
        env.submit(
            transactions::PaymentBuilder {
            alice, bob, STAmount{XRP(20)}}, alice).ter, tecLIMIT_EXCEEDED);
        env.close();
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce: helpers
//------------------------------------------------------------------------------

namespace {

// the fee TxTest::submit puts on every transaction
XRPAmount const kFee{10};

// owner sends a payment
TER
pay(TxTest& env, Account const& owner, Account const& to, STAmount const& amount)
{
    return env.submit(transactions::PaymentBuilder{owner, to, amount}, owner).ter;
}

// delegate sends a payment on the owner's behalf
TER
payFor(
    TxTest& env,
    Account const& delegate,
    Account const& owner,
    Account const& to,
    STAmount const& amount)
{
    return env.submit(transactions::PaymentBuilder{owner, to, amount}.setDelegate(delegate), delegate)
        .ter;
}

// owner gives delegate permission to send payments (DelegateSet)
// a permission value is the transaction type + 1
void
grantPayment(TxTest& env, Account const& owner, Account const& delegate)
{
    auto permission = STObject::makeInnerObject(sfPermission);
    permission.setFieldU32(sfPermissionValue, static_cast<std::uint32_t>(ttPAYMENT) + 1);
    STArray permissions;
    permissions.push_back(permission);

    ASSERT_EQ(
        env.submit(transactions::DelegateSetBuilder{owner, delegate, permissions}, owner).ter,
        tesSUCCESS);
    env.close();
}

// owner's account-level payment limit for an asset
std::shared_ptr<SLE const>
readLimit(TxTest& env, Account const& owner, Asset const& asset)
{
    return env.getOpenLedger().read(keylet::spendingLimit(owner, asset, ttPAYMENT));
}

// owner's payment limit for one delegate
std::shared_ptr<SLE const>
readLimit(TxTest& env, Account const& owner, Account const& delegate, Asset const& asset)
{
    return env.getOpenLedger().read(keylet::spendingLimit(owner, delegate, asset, ttPAYMENT));
}

XRPAmount
xrpBalance(TxTest& env, Account const& account)
{
    return env.getAccountRoot(account).getBalance().xrp();
}

// creates gw (with DefaultRipple so payments can pass through it),
// gives each holder a usd trust line, and has gw send each holder usd
void
setupIou(
    TxTest& env,
    Account const& gw,
    IOU const& usd,
    std::vector<Account> const& holders,
    int trustLimit,
    int issued)
{
    env.createAccount(gw, XRP(10000), asfDefaultRipple);
    for (auto const& holder : holders)
        env.createAccount(holder, XRP(10000), asfDefaultRipple);
    env.close();

    for (auto const& holder : holders)
    {
        ASSERT_EQ(
            env.submit(
                   transactions::TrustSetBuilder{holder}.setLimitAmount(usd.amount(trustLimit)),
                   holder)
                .ter,
            tesSUCCESS);
    }
    env.close();

    if (issued == 0)
        return;
    for (auto const& holder : holders)
    {
        ASSERT_EQ(pay(env, gw, holder, usd.amount(issued)), tesSUCCESS);
    }
    env.close();
}

}  // namespace

//------------------------------------------------------------------------------
// SpendingLimitEnforce: each cap at, below and above its threshold
//------------------------------------------------------------------------------

// also covers: the owner's fee is not counted, a breach charges only the fee
TEST(SpendingLimitEnforce, transaction_spend_max_threshold)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // below the cap
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();

    // exactly the cap: alice also pays the fee, but the fee isn't counted
    auto balance = xrpBalance(env, alice);
    EXPECT_EQ(pay(env, alice, bob, XRP(10)), tesSUCCESS);
    env.close();
    EXPECT_EQ(xrpBalance(env, alice), balance - XRP(10) - kFee);

    // one drop over the cap: only the fee is charged
    balance = xrpBalance(env, alice);
    auto const bobBalance = xrpBalance(env, bob);
    EXPECT_EQ(pay(env, alice, bob, XRP(10) + XRPAmount{1}), tecLIMIT_EXCEEDED);
    env.close();
    EXPECT_EQ(xrpBalance(env, alice), balance - kFee);
    EXPECT_EQ(xrpBalance(env, bob), bobBalance);

    // the failed payment was not counted
    auto const sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 2);
}

TEST(SpendingLimitEnforce, max_transactions_threshold)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(2),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // payments 1 and 2 are allowed
    EXPECT_EQ(pay(env, alice, bob, XRP(1)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(1)), tesSUCCESS);
    env.close();

    // payment 3 is not, however small
    EXPECT_EQ(pay(env, alice, bob, XRPAmount{1}), tecLIMIT_EXCEEDED);
    env.close();

    auto const sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 2);
}

TEST(SpendingLimitEnforce, spending_maximum_threshold)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{XRP(10).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // below the total
    EXPECT_EQ(pay(env, alice, bob, XRP(4)), tesSUCCESS);
    env.close();

    // 7 alone is fine, but 4 + 7 would pass the total
    EXPECT_EQ(pay(env, alice, bob, XRP(7)), tecLIMIT_EXCEEDED);
    env.close();

    auto sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{XRP(4).drops()});

    // 4 + 6 is exactly the total
    EXPECT_EQ(pay(env, alice, bob, XRP(6)), tesSUCCESS);
    env.close();

    // nothing more, not even one drop
    EXPECT_EQ(pay(env, alice, bob, XRPAmount{1}), tecLIMIT_EXCEEDED);
    env.close();

    sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{XRP(10).drops()});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 2);
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce: usage
//------------------------------------------------------------------------------

TEST(SpendingLimitEnforce, usage_accumulates)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setSpendingMaximum(Number{XRP(100).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();

    auto const sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{XRP(10).drops()});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 2);
}

TEST(SpendingLimitEnforce, update_resets_usage)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    auto const setLimit = [&] {
        return env
            .submit(
                transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                    .setSpendingMaximum(Number{XRP(10).drops()}),
                alice)
            .ter;
    };

    ASSERT_EQ(setLimit(), tesSUCCESS);
    env.close();

    // use most of the total, then the next payment doesn't fit
    EXPECT_EQ(pay(env, alice, bob, XRP(8)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tecLIMIT_EXCEEDED);
    env.close();

    // the same limit again is a new grant: usage starts over
    EXPECT_EQ(setLimit(), tesSUCCESS);
    env.close();

    auto sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{0});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);

    // so the payment that failed now fits
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();

    sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{XRP(5).drops()});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce: delegates and scope
//------------------------------------------------------------------------------

// the delegate pays the fee, so all of alice's decrease is the payment
TEST(SpendingLimitEnforce, delegate_fee_not_counted)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(carol, XRP(10000));
    grantPayment(env, alice, carol);

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setTransactionSpendMax(Number{XRP(10).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // carol pays exactly the cap from alice's account
    auto const aliceBalance = xrpBalance(env, alice);
    auto const carolBalance = xrpBalance(env, carol);
    EXPECT_EQ(payFor(env, carol, alice, bob, XRP(10)), tesSUCCESS);
    env.close();

    // alice lost only the payment, carol only the fee
    EXPECT_EQ(xrpBalance(env, alice), aliceBalance - XRP(10));
    EXPECT_EQ(xrpBalance(env, carol), carolBalance - kFee);

    auto const sle = readLimit(env, alice, carol, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);

    // one drop over the cap fails
    EXPECT_EQ(payFor(env, carol, alice, bob, XRP(10) + XRPAmount{1}), tecLIMIT_EXCEEDED);
}

TEST(SpendingLimitEnforce, account_level_limit_does_not_bind_delegate)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(carol, XRP(10000));
    grantPayment(env, alice, carol);

    // alice limits only her own payments
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // carol has no limit of her own
    EXPECT_EQ(payFor(env, carol, alice, bob, XRP(20)), tesSUCCESS);
    env.close();

    // alice herself is still limited
    EXPECT_EQ(pay(env, alice, bob, XRP(20)), tecLIMIT_EXCEEDED);
    env.close();

    // carol's payment did not use alice's limit
    auto const sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);
}

TEST(SpendingLimitEnforce, delegate_limit_binds_only_that_delegate)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const carol("carol");
    Account const dave("dave");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(carol, XRP(10000));
    env.createAccount(dave, XRP(10000));
    grantPayment(env, alice, carol);
    grantPayment(env, alice, dave);

    // alice limits carol only
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setTransactionSpendMax(Number{XRP(10).drops()}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(payFor(env, carol, alice, bob, XRP(20)), tecLIMIT_EXCEEDED);
    env.close();

    // dave and alice are not limited
    EXPECT_EQ(payFor(env, dave, alice, bob, XRP(20)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(20)), tesSUCCESS);
    env.close();

    // neither payment used carol's limit
    auto const sle = readLimit(env, alice, carol, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);
}

// spec §3.2: only limits for the assets a payment actually spends are checked
TEST(SpendingLimitEnforce, other_asset_limit_untouched)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(gw, XRP(10000));

    // alice may make one usd payment
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // xrp payments don't count toward it
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();

    auto const sle = readLimit(env, alice, usd.asset());
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce: each asset kind
//------------------------------------------------------------------------------

// a trust line keeps one balance, from the side of the account whose ID
// sorts lower, so the check reads it differently when alice is "low" or
// "high". The issuer names are searched so that both cases are run.
TEST(SpendingLimitEnforce, iou_owner_low_and_high)
{
    Account const alice("alice");
    Account const bob("bob");

    std::optional<Account> belowAlice;
    std::optional<Account> aboveAlice;
    for (std::string_view const name : {"gw1", "gw2", "gw3", "gw4", "gw5", "gw6", "gw7", "gw8"})
    {
        Account const gw(name);
        if (gw.id() < alice.id())
        {
            if (!belowAlice)
                belowAlice.emplace(gw);
        }
        else if (!aboveAlice)
        {
            aboveAlice.emplace(gw);
        }
    }
    ASSERT_TRUE(belowAlice && aboveAlice) << "add more issuer names";

    for (auto const& gw : {*belowAlice, *aboveAlice})
    {
        bool const aliceIsLow = alice.id() < gw.id();
        SCOPED_TRACE(aliceIsLow ? "alice is low" : "alice is high");

        TxTest env;
        IOU const usd("USD", gw);
        setupIou(env, gw, usd, {alice, bob}, 100, 50);

        auto const line = env.getOpenLedger().read(keylet::trustLine(alice.id(), usd.issue()));
        ASSERT_NE(line, nullptr);
        EXPECT_EQ(line->getFieldAmount(sfLowLimit).getIssuer() == alice.id(), aliceIsLow);

        ASSERT_EQ(
            env.submit(
                   transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                       .setTransactionSpendMax(Number{10})
                       .setSpendingMaximum(Number{100}),
                   alice)
                .ter,
            tesSUCCESS);
        env.close();

        EXPECT_EQ(pay(env, alice, bob, usd.amount(5)), tesSUCCESS);
        env.close();
        EXPECT_EQ(pay(env, alice, bob, usd.amount(11)), tecLIMIT_EXCEEDED);
        env.close();

        EXPECT_EQ(env.getBalance(alice.id(), usd), usd.amount(45));
        EXPECT_EQ(env.getBalance(bob.id(), usd), usd.amount(55));

        auto const sle = readLimit(env, alice, usd.asset());
        ASSERT_NE(sle, nullptr);
        EXPECT_EQ((*sle)[sfSpendingTotal], Number{5});
        EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);
    }
}

// a payment that empties alice's trust line deletes it; what she had still counts
TEST(SpendingLimitEnforce, iou_trust_line_deleted)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    setupIou(env, gw, usd, {alice, bob}, 100, 10);

    // alice lowers her trust limit to 0, so the line goes once it's empty
    ASSERT_EQ(
        env.submit(transactions::TrustSetBuilder{alice}.setLimitAmount(usd.amount(0)), alice).ter,
        tesSUCCESS);
    env.close();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setTransactionSpendMax(Number{10})
                   .setSpendingMaximum(Number{100}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // alice sends everything she has
    EXPECT_EQ(pay(env, alice, bob, usd.amount(10)), tesSUCCESS);
    env.close();

    // the line is gone, and the 10 usd were counted
    ASSERT_EQ(env.getOpenLedger().read(keylet::trustLine(alice.id(), usd.issue())), nullptr);
    auto const sle = readLimit(env, alice, usd.asset());
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{10});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);
}

TEST(SpendingLimitEnforce, mpt)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gateway");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(gw, XRP(10000));

    // the issuance id comes from gw's sequence when it's created;
    // CanTransfer lets holders pay each other
    auto const mptID = makeMptID(env.getAccountRoot(gw).getSequence(), gw.id());
    ASSERT_EQ(
        env.submit(transactions::MPTokenIssuanceCreateBuilder{gw}.setFlags(tfMPTCanTransfer), gw)
            .ter,
        tesSUCCESS);
    env.close();

    // alice and bob opt in to hold it
    ASSERT_EQ(env.submit(transactions::MPTokenAuthorizeBuilder{alice, mptID}, alice).ter, tesSUCCESS);
    ASSERT_EQ(env.submit(transactions::MPTokenAuthorizeBuilder{bob, mptID}, bob).ter, tesSUCCESS);
    env.close();

    auto const mpt = [&](std::uint64_t value) { return STAmount{MPTIssue{mptID}, value}; };
    ASSERT_EQ(pay(env, gw, alice, mpt(100)), tesSUCCESS);
    env.close();

    Asset const asset{MPTIssue{mptID}};
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, asset}
                   .setTransactionSpendMax(Number{10})
                   .setSpendingMaximum(Number{100}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(pay(env, alice, bob, mpt(5)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, mpt(11)), tecLIMIT_EXCEEDED);
    env.close();

    auto const token = env.getOpenLedger().read(keylet::mptoken(mptID, alice.id()));
    ASSERT_NE(token, nullptr);
    EXPECT_EQ(token->getFieldU64(sfMPTAmount), 95);

    auto const sle = readLimit(env, alice, asset);
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{5});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 1);
}

//------------------------------------------------------------------------------
// SpendingLimitEnforce: payment shapes
//------------------------------------------------------------------------------

// the limit counts what was delivered, not the Amount field
TEST(SpendingLimitEnforce, partial_payment_counts_delivered)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    setupIou(env, gw, usd, {alice}, 100, 50);

    // bob can only receive 5 usd
    env.createAccount(bob, XRP(10000), asfDefaultRipple);
    ASSERT_EQ(
        env.submit(transactions::TrustSetBuilder{bob}.setLimitAmount(usd.amount(5)), bob).ter,
        tesSUCCESS);
    env.close();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setTransactionSpendMax(Number{8})
                   .setSpendingMaximum(Number{100}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // asks for 20 (over the cap), delivers 5 (under it)
    EXPECT_EQ(
        env.submit(
               transactions::PaymentBuilder{alice, bob, usd.amount(20)}.setFlags(tfPartialPayment),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(env.getBalance(bob.id(), usd), usd.amount(5));
    EXPECT_EQ(env.getBalance(alice.id(), usd), usd.amount(45));

    auto const sle = readLimit(env, alice, usd.asset());
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{5});
}

// the issuer's transfer fee leaves alice's line too, so it counts
TEST(SpendingLimitEnforce, iou_transfer_fee_counted)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    setupIou(env, gw, usd, {alice, bob}, 1000, 0);
    ASSERT_EQ(pay(env, gw, alice, usd.amount(1000)), tesSUCCESS);
    env.close();

    // gw charges 1% on transfers between holders
    ASSERT_EQ(
        env.submit(transactions::AccountSetBuilder{gw}.setTransferRate(1'010'000'000U), gw).ter,
        tesSUCCESS);
    env.close();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setTransactionSpendMax(Number{500})
                   .setSpendingMaximum(Number{1000}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // bob gets 500, alice pays 505
    EXPECT_EQ(
        env.submit(
               transactions::PaymentBuilder{alice, bob, usd.amount(500)}.setSendMax(
                   usd.amount(600)),
               alice)
            .ter,
        tecLIMIT_EXCEEDED);
    env.close();
    EXPECT_EQ(env.getBalance(alice.id(), usd), usd.amount(1000));

    // bob gets 495, alice pays 499.95
    EXPECT_EQ(
        env.submit(
               transactions::PaymentBuilder{alice, bob, usd.amount(495)}.setSendMax(
                   usd.amount(600)),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(env.getBalance(alice.id(), usd), usd.amount(Number{50005, -2}));
    EXPECT_EQ(env.getBalance(bob.id(), usd), usd.amount(495));

    auto const sle = readLimit(env, alice, usd.asset());
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], (Number{49995, -2}));
}

//------------------------------------------------------------------------------
// SpendingLimitDelete: helpers
//------------------------------------------------------------------------------

namespace {

// AccountDelete needs the account's sequence to be 256 ledgers old, and a fee
// of one owner reserve (2 xrp in TxTest). TxTest::submit always sets a 10 drop
// fee, so this sets the sequence and fee itself and submits the signed STTx.
TER
deleteAccount(TxTest& env, Account const& account, Account const& destination)
{
    while (env.getOpenLedger().seq() < env.getAccountRoot(account).getSequence() + 255)
        env.close();

    transactions::AccountDeleteBuilder builder{account, destination};
    builder.setSequence(env.getAccountRoot(account).getSequence());
    builder.setFee(XRP(2));
    return env.submit(builder.build(account.pk(), account.sk()).getSTTx()).ter;
}

}  // namespace

//------------------------------------------------------------------------------
// SpendingLimitDelete: deleting
//------------------------------------------------------------------------------

TEST(SpendingLimitDelete, delete_account_level)
{
    TxTest env;
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount + 1);

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // the entry is gone, the reserve is back, the directory is empty
    EXPECT_EQ(readLimit(env, alice, Asset{xrpIssue()}), nullptr);
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount);
    EXPECT_TRUE(dirIsEmpty(env.getClosedLedger(), keylet::ownerDir(alice.id())));
}

TEST(SpendingLimitDelete, delete_delegate_specific)
{
    TxTest env;
    Account const alice("alice");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount);
    EXPECT_TRUE(dirIsEmpty(env.getClosedLedger(), keylet::ownerDir(alice.id())));
}

TEST(SpendingLimitDelete, deletes_only_that_limit)
{
    TxTest env;
    Account const alice("alice");
    Account const carol("carol");
    Account const gw("gateway");
    IOU const usd("USD", gw);
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));
    env.createAccount(gw, XRP(10000));

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    // three limits: alice's xrp, carol's xrp, alice's usd
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, usd.asset()}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount + 3);

    // delete carol's xrp limit
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // only that one is gone
    EXPECT_EQ(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
    EXPECT_NE(readLimit(env, alice, Asset{xrpIssue()}), nullptr);
    EXPECT_NE(readLimit(env, alice, usd.asset()), nullptr);
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount + 2);
    EXPECT_FALSE(dirIsEmpty(env.getClosedLedger(), keylet::ownerDir(alice.id())));
}

// the limit is gone, so its usage is gone too
TEST(SpendingLimitDelete, usage_gone_after_delete)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));

    auto const setLimit = [&] {
        return env
            .submit(
                transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                    .setSpendingMaximum(Number{XRP(10).drops()}),
                alice)
            .ter;
    };

    ASSERT_EQ(setLimit(), tesSUCCESS);
    env.close();

    EXPECT_EQ(pay(env, alice, bob, XRP(8)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tecLIMIT_EXCEEDED);
    env.close();

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // no limit: the payment that failed now goes through
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();

    // a new limit starts with no usage
    ASSERT_EQ(setLimit(), tesSUCCESS);
    env.close();

    auto const sle = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(sle, nullptr);
    EXPECT_EQ((*sle)[sfSpendingTotal], Number{0});
    EXPECT_EQ(sle->getFieldU32(sfTransactionCount), 0);
}

//------------------------------------------------------------------------------
// SpendingLimitDelete: errors
//------------------------------------------------------------------------------

TEST(SpendingLimitDelete, amendment_disabled)
{
    TxTest env{allFeatures() - featureSpendingLimits};
    ASSERT_FALSE(env.isEnabled(featureSpendingLimits));

    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        temDISABLED);
}

TEST(SpendingLimitDelete, authorize_self)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(alice),
               alice)
            .ter,
        temMALFORMED);
}

TEST(SpendingLimitDelete, bad_asset)
{
    TxTest env;
    Account const alice("alice");
    env.createAccount(alice, XRP(10000));

    // the reserved "bad" currency code
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{
                   alice, ttPAYMENT, Asset{Issue{badCurrency(), alice.id()}}},
               alice)
            .ter,
        temBAD_CURRENCY);
}

TEST(SpendingLimitDelete, limit_does_not_exist)
{
    TxTest env;
    Account const alice("alice");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));

    // nothing to delete
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        tecNO_ENTRY);
    env.close();

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // the account-level limit is a different entry from a limit on carol
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol),
               alice)
            .ter,
        tecNO_ENTRY);
    env.close();

    // deleting twice: the second one finds nothing
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        tesSUCCESS);
    env.close();
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}},
               alice)
            .ter,
        tecNO_ENTRY);
}

TEST(SpendingLimitDelete, not_delegable)
{
    TxTest env;
    Account const alice("alice");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(carol, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    // carol tries to delete her own limit on alice's behalf
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setDelegate(carol),
               carol)
            .ter,
        temINVALID);
    env.close();

    EXPECT_NE(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
}

//------------------------------------------------------------------------------
// SpendingLimitDelete: account deletion
//------------------------------------------------------------------------------

// spec §3.5.4: limits on a delegate outlive the delegate's account,
// and the owner can still delete them
TEST(SpendingLimitDelete, delegate_account_deleted)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(carol, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    auto const ownerCount = env.getAccountRoot(alice).getOwnerCount();

    // carol deletes her account, sending what's left to bob
    ASSERT_EQ(deleteAccount(env, carol, bob), tesSUCCESS);
    env.close();
    ASSERT_EQ(env.getOpenLedger().read(keylet::account(carol.id())), nullptr);

    // the limit on carol is still there, and alice still pays its reserve
    EXPECT_NE(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount);

    // alice can delete it even though carol's account is gone
    EXPECT_EQ(
        env.submit(
               transactions::SpendingLimitDeleteBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
    EXPECT_EQ(env.getAccountRoot(alice).getOwnerCount(), ownerCount - 1);
}

// limits don't block AccountDelete: they're deleted with the owner's account
TEST(SpendingLimitDelete, owner_account_deleted)
{
    TxTest env;
    Account const alice("alice");
    Account const bob("bob");
    Account const carol("carol");
    env.createAccount(alice, XRP(10000));
    env.createAccount(bob, XRP(10000));
    env.createAccount(carol, XRP(10000));

    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setAuthorize(carol)
                   .setMaxTransactions(1),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    EXPECT_EQ(deleteAccount(env, alice, bob), tesSUCCESS);
    env.close();

    EXPECT_EQ(env.getOpenLedger().read(keylet::account(alice.id())), nullptr);
    EXPECT_EQ(readLimit(env, alice, Asset{xrpIssue()}), nullptr);
    EXPECT_EQ(readLimit(env, alice, carol, Asset{xrpIssue()}), nullptr);
}

//------------------------------------------------------------------------------
// Spending Limits without the amendments that enable large Numbers
//------------------------------------------------------------------------------

// The NUMBER fields (TransactionSpendMax, SpendingMaximum, SpendingTotal)
// need Number's large mantissa scale. Before featureSpendingLimits was added
// to Rules.cpp, only these amendments turned it on, so with all of them off
// every limit with an amount failed preflight with temMALFORMED.
TEST(SpendingLimitSet, without_large_number_amendments)
{
    TxTest env{
        allFeatures() - featureSingleAssetVault - featureLendingProtocol - featureMPTokensV2 -
        fixCleanup3_2_0 - fixCleanup3_3_0};
    ASSERT_TRUE(env.isEnabled(featureSpendingLimits));
    ASSERT_FALSE(env.isEnabled(featureSingleAssetVault));
    ASSERT_FALSE(env.isEnabled(featureLendingProtocol));
    ASSERT_FALSE(env.isEnabled(featureMPTokensV2));
    ASSERT_FALSE(env.isEnabled(fixCleanup3_2_0));
    ASSERT_FALSE(env.isEnabled(fixCleanup3_3_0));

    Account const alice("alice");
    Account const bob("bob");
    Account const gw("gw");
    IOU const usd("USD", gw);
    env.createAccount(bob, XRP(10000));
    setupIou(env, gw, usd, {alice}, 1000, 100);

    // XRP limit with both amount fields
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{xrpIssue()}}
                   .setTransactionSpendMax(Number{XRP(10).drops()})
                   .setSpendingMaximum(Number{XRP(25).drops()}),
               alice)
            .ter,
        tesSUCCESS);

    // IOU limit with a fractional amount
    ASSERT_EQ(
        env.submit(
               transactions::SpendingLimitSetBuilder{alice, ttPAYMENT, Asset{usd.issue()}}
                   .setTransactionSpendMax(Number{15, -1}),
               alice)
            .ter,
        tesSUCCESS);
    env.close();

    auto const xrpLimit = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(xrpLimit, nullptr);
    EXPECT_EQ((*xrpLimit)[sfTransactionSpendMax], Number{XRP(10).drops()});
    EXPECT_EQ((*xrpLimit)[sfSpendingMaximum], Number{XRP(25).drops()});

    auto const usdLimit = readLimit(env, alice, Asset{usd.issue()});
    ASSERT_NE(usdLimit, nullptr);
    EXPECT_EQ((*usdLimit)[sfTransactionSpendMax], (Number{15, -1}));

    // enforcement works too
    EXPECT_EQ(pay(env, alice, bob, XRP(5)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, bob, XRP(11)), tecLIMIT_EXCEEDED);
    env.close();
    EXPECT_EQ(pay(env, alice, gw, usd.amount(1)), tesSUCCESS);
    env.close();
    EXPECT_EQ(pay(env, alice, gw, usd.amount(2)), tecLIMIT_EXCEEDED);
    env.close();

    auto const xrpAfter = readLimit(env, alice, Asset{xrpIssue()});
    ASSERT_NE(xrpAfter, nullptr);
    EXPECT_EQ(xrpAfter->getFieldU32(sfTransactionCount), 1);
    EXPECT_EQ((*xrpAfter)[sfSpendingTotal], Number{XRP(5).drops()});

    auto const usdAfter = readLimit(env, alice, Asset{usd.issue()});
    ASSERT_NE(usdAfter, nullptr);
    EXPECT_EQ(usdAfter->getFieldU32(sfTransactionCount), 1);
}

}  // namespace xrpl::test
