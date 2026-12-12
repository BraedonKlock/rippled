#include <xrpl/basics/Number.h>
#include <xrpl/protocol/Asset.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/Issue.h>
#include <xrpl/protocol/MPTIssue.h>
#include <xrpl/protocol/SField.h>
#include <xrpl/protocol/STAmount.h>
#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STNumber.h>
#include <xrpl/protocol/TER.h>
#include <xrpl/protocol/TxFormats.h>
#include <xrpl/protocol/UintTypes.h>
#include <xrpl/protocol_autogen/transactions/Payment.h>
#include <xrpl/protocol_autogen/transactions/SpendingLimitSet.h>
#include <xrpl/protocol_autogen/transactions/VaultCreate.h>

#include <gtest/gtest.h>
#include <helpers/Account.h>
#include <helpers/IOU.h>
#include <helpers/TxTest.h>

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

    // 20 xrp is over limit
    EXPECT_EQ(
        env.submit(
            transactions::PaymentBuilder {
            alice, bob, STAmount{XRP(20)}}, alice).ter, tecLIMIT_EXCEEDED);
        env.close();
}
} // namespace xrpl::test
