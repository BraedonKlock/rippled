// Auto-generated unit tests for ledger entry SpendingLimit


#include <gtest/gtest.h>

#include <protocol_autogen/TestHelpers.h>

#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol_autogen/ledger_entries/SpendingLimit.h>
#include <xrpl/protocol_autogen/ledger_entries/Ticket.h>

#include <string>

namespace xrpl::ledger_entries {

// 1 & 4) Set fields via builder setters, build, then read them back via
// wrapper getters. After build(), validate() should succeed for both the
// builder's STObject and the wrapper's SLE.
TEST(SpendingLimitTests, BuilderSettersRoundTrip)
{
    UInt256 const index{1u};

    auto const ownerValue = canonical_ACCOUNT();
    auto const authorizeValue = canonical_ACCOUNT();
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();
    auto const transactionSpendMaxValue = canonical_NUMBER();
    auto const spendingMaximumValue = canonical_NUMBER();
    auto const spendingTotalValue = canonical_NUMBER();
    auto const maxTransactionsValue = canonical_UINT32();
    auto const transactionCountValue = canonical_UINT32();
    auto const ownerNodeValue = canonical_UINT64();
    auto const previousTxnIDValue = canonical_UINT256();
    auto const previousTxnLgrSeqValue = canonical_UINT32();

    SpendingLimitBuilder builder{
        ownerValue,
        limitedTransactionTypeValue,
        assetValue,
        transactionCountValue,
        ownerNodeValue,
        previousTxnIDValue,
        previousTxnLgrSeqValue
    };

    builder.setAuthorize(authorizeValue);
    builder.setTransactionSpendMax(transactionSpendMaxValue);
    builder.setSpendingMaximum(spendingMaximumValue);
    builder.setSpendingTotal(spendingTotalValue);
    builder.setMaxTransactions(maxTransactionsValue);

    builder.setLedgerIndex(index);
    builder.setFlags(0x1u);

    EXPECT_TRUE(builder.validate());

    auto const entry = builder.build(index);

    EXPECT_TRUE(entry.validate());

    {
        auto const& expected = ownerValue;
        auto const actual = entry.getOwner();
        expectEqualField(expected, actual, "sfOwner");
    }

    {
        auto const& expected = limitedTransactionTypeValue;
        auto const actual = entry.getLimitedTransactionType();
        expectEqualField(expected, actual, "sfLimitedTransactionType");
    }

    {
        auto const& expected = assetValue;
        auto const actual = entry.getAsset();
        expectEqualField(expected, actual, "sfAsset");
    }

    {
        auto const& expected = transactionCountValue;
        auto const actual = entry.getTransactionCount();
        expectEqualField(expected, actual, "sfTransactionCount");
    }

    {
        auto const& expected = ownerNodeValue;
        auto const actual = entry.getOwnerNode();
        expectEqualField(expected, actual, "sfOwnerNode");
    }

    {
        auto const& expected = previousTxnIDValue;
        auto const actual = entry.getPreviousTxnID();
        expectEqualField(expected, actual, "sfPreviousTxnID");
    }

    {
        auto const& expected = previousTxnLgrSeqValue;
        auto const actual = entry.getPreviousTxnLgrSeq();
        expectEqualField(expected, actual, "sfPreviousTxnLgrSeq");
    }

    {
        auto const& expected = authorizeValue;
        auto const actualOpt = entry.getAuthorize();
        ASSERT_TRUE(actualOpt.has_value());
        expectEqualField(expected, *actualOpt, "sfAuthorize");
        EXPECT_TRUE(entry.hasAuthorize());
    }

    {
        auto const& expected = transactionSpendMaxValue;
        auto const actualOpt = entry.getTransactionSpendMax();
        ASSERT_TRUE(actualOpt.has_value());
        expectEqualField(expected, *actualOpt, "sfTransactionSpendMax");
        EXPECT_TRUE(entry.hasTransactionSpendMax());
    }

    {
        auto const& expected = spendingMaximumValue;
        auto const actualOpt = entry.getSpendingMaximum();
        ASSERT_TRUE(actualOpt.has_value());
        expectEqualField(expected, *actualOpt, "sfSpendingMaximum");
        EXPECT_TRUE(entry.hasSpendingMaximum());
    }

    {
        auto const& expected = spendingTotalValue;
        auto const actualOpt = entry.getSpendingTotal();
        ASSERT_TRUE(actualOpt.has_value());
        expectEqualField(expected, *actualOpt, "sfSpendingTotal");
        EXPECT_TRUE(entry.hasSpendingTotal());
    }

    {
        auto const& expected = maxTransactionsValue;
        auto const actualOpt = entry.getMaxTransactions();
        ASSERT_TRUE(actualOpt.has_value());
        expectEqualField(expected, *actualOpt, "sfMaxTransactions");
        EXPECT_TRUE(entry.hasMaxTransactions());
    }

    EXPECT_TRUE(entry.hasLedgerIndex());
    auto const ledgerIndex = entry.getLedgerIndex();
    ASSERT_TRUE(ledgerIndex.has_value());
    EXPECT_EQ(*ledgerIndex, index);
    EXPECT_EQ(entry.getKey(), index);
}

// 2 & 4) Start from an SLE, set fields directly on it, construct a builder
// from that SLE, build a new wrapper, and verify all fields (and validate()).
TEST(SpendingLimitTests, BuilderFromSleRoundTrip)
{
    UInt256 const index{2u};

    auto const ownerValue = canonical_ACCOUNT();
    auto const authorizeValue = canonical_ACCOUNT();
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();
    auto const transactionSpendMaxValue = canonical_NUMBER();
    auto const spendingMaximumValue = canonical_NUMBER();
    auto const spendingTotalValue = canonical_NUMBER();
    auto const maxTransactionsValue = canonical_UINT32();
    auto const transactionCountValue = canonical_UINT32();
    auto const ownerNodeValue = canonical_UINT64();
    auto const previousTxnIDValue = canonical_UINT256();
    auto const previousTxnLgrSeqValue = canonical_UINT32();

    auto sle = std::make_shared<SLE>(SpendingLimit::entryType, index);

    sle->at(sfOwner) = ownerValue;
    sle->at(sfAuthorize) = authorizeValue;
    sle->at(sfLimitedTransactionType) = limitedTransactionTypeValue;
    sle->at(sfAsset) = STIssue(sfAsset, assetValue);
    sle->at(sfTransactionSpendMax) = transactionSpendMaxValue;
    sle->at(sfSpendingMaximum) = spendingMaximumValue;
    sle->at(sfSpendingTotal) = spendingTotalValue;
    sle->at(sfMaxTransactions) = maxTransactionsValue;
    sle->at(sfTransactionCount) = transactionCountValue;
    sle->at(sfOwnerNode) = ownerNodeValue;
    sle->at(sfPreviousTxnID) = previousTxnIDValue;
    sle->at(sfPreviousTxnLgrSeq) = previousTxnLgrSeqValue;

    SpendingLimitBuilder builderFromSle{sle};
    EXPECT_TRUE(builderFromSle.validate());

    auto const entryFromBuilder = builderFromSle.build(index);

    SpendingLimit entryFromSle{sle};
    EXPECT_TRUE(entryFromBuilder.validate());
    EXPECT_TRUE(entryFromSle.validate());

    {
        auto const& expected = ownerValue;

        auto const fromSle = entryFromSle.getOwner();
        auto const fromBuilder = entryFromBuilder.getOwner();

        expectEqualField(expected, fromSle, "sfOwner");
        expectEqualField(expected, fromBuilder, "sfOwner");
    }

    {
        auto const& expected = limitedTransactionTypeValue;

        auto const fromSle = entryFromSle.getLimitedTransactionType();
        auto const fromBuilder = entryFromBuilder.getLimitedTransactionType();

        expectEqualField(expected, fromSle, "sfLimitedTransactionType");
        expectEqualField(expected, fromBuilder, "sfLimitedTransactionType");
    }

    {
        auto const& expected = assetValue;

        auto const fromSle = entryFromSle.getAsset();
        auto const fromBuilder = entryFromBuilder.getAsset();

        expectEqualField(expected, fromSle, "sfAsset");
        expectEqualField(expected, fromBuilder, "sfAsset");
    }

    {
        auto const& expected = transactionCountValue;

        auto const fromSle = entryFromSle.getTransactionCount();
        auto const fromBuilder = entryFromBuilder.getTransactionCount();

        expectEqualField(expected, fromSle, "sfTransactionCount");
        expectEqualField(expected, fromBuilder, "sfTransactionCount");
    }

    {
        auto const& expected = ownerNodeValue;

        auto const fromSle = entryFromSle.getOwnerNode();
        auto const fromBuilder = entryFromBuilder.getOwnerNode();

        expectEqualField(expected, fromSle, "sfOwnerNode");
        expectEqualField(expected, fromBuilder, "sfOwnerNode");
    }

    {
        auto const& expected = previousTxnIDValue;

        auto const fromSle = entryFromSle.getPreviousTxnID();
        auto const fromBuilder = entryFromBuilder.getPreviousTxnID();

        expectEqualField(expected, fromSle, "sfPreviousTxnID");
        expectEqualField(expected, fromBuilder, "sfPreviousTxnID");
    }

    {
        auto const& expected = previousTxnLgrSeqValue;

        auto const fromSle = entryFromSle.getPreviousTxnLgrSeq();
        auto const fromBuilder = entryFromBuilder.getPreviousTxnLgrSeq();

        expectEqualField(expected, fromSle, "sfPreviousTxnLgrSeq");
        expectEqualField(expected, fromBuilder, "sfPreviousTxnLgrSeq");
    }

    {
        auto const& expected = authorizeValue;

        auto const fromSleOpt = entryFromSle.getAuthorize();
        auto const fromBuilderOpt = entryFromBuilder.getAuthorize();

        ASSERT_TRUE(fromSleOpt.has_value());
        ASSERT_TRUE(fromBuilderOpt.has_value());

        expectEqualField(expected, *fromSleOpt, "sfAuthorize");
        expectEqualField(expected, *fromBuilderOpt, "sfAuthorize");
    }

    {
        auto const& expected = transactionSpendMaxValue;

        auto const fromSleOpt = entryFromSle.getTransactionSpendMax();
        auto const fromBuilderOpt = entryFromBuilder.getTransactionSpendMax();

        ASSERT_TRUE(fromSleOpt.has_value());
        ASSERT_TRUE(fromBuilderOpt.has_value());

        expectEqualField(expected, *fromSleOpt, "sfTransactionSpendMax");
        expectEqualField(expected, *fromBuilderOpt, "sfTransactionSpendMax");
    }

    {
        auto const& expected = spendingMaximumValue;

        auto const fromSleOpt = entryFromSle.getSpendingMaximum();
        auto const fromBuilderOpt = entryFromBuilder.getSpendingMaximum();

        ASSERT_TRUE(fromSleOpt.has_value());
        ASSERT_TRUE(fromBuilderOpt.has_value());

        expectEqualField(expected, *fromSleOpt, "sfSpendingMaximum");
        expectEqualField(expected, *fromBuilderOpt, "sfSpendingMaximum");
    }

    {
        auto const& expected = spendingTotalValue;

        auto const fromSleOpt = entryFromSle.getSpendingTotal();
        auto const fromBuilderOpt = entryFromBuilder.getSpendingTotal();

        ASSERT_TRUE(fromSleOpt.has_value());
        ASSERT_TRUE(fromBuilderOpt.has_value());

        expectEqualField(expected, *fromSleOpt, "sfSpendingTotal");
        expectEqualField(expected, *fromBuilderOpt, "sfSpendingTotal");
    }

    {
        auto const& expected = maxTransactionsValue;

        auto const fromSleOpt = entryFromSle.getMaxTransactions();
        auto const fromBuilderOpt = entryFromBuilder.getMaxTransactions();

        ASSERT_TRUE(fromSleOpt.has_value());
        ASSERT_TRUE(fromBuilderOpt.has_value());

        expectEqualField(expected, *fromSleOpt, "sfMaxTransactions");
        expectEqualField(expected, *fromBuilderOpt, "sfMaxTransactions");
    }

    EXPECT_EQ(entryFromSle.getKey(), index);
    EXPECT_EQ(entryFromBuilder.getKey(), index);
}

// 3) Verify wrapper throws when constructed from wrong ledger entry type.
TEST(SpendingLimitTests, WrapperThrowsOnWrongEntryType)
{
    UInt256 const index{3u};

    // Build a valid ledger entry of a different type
    // Ticket requires: Account, OwnerNode, TicketSequence, PreviousTxnID, PreviousTxnLgrSeq
    // Check requires: Account, Destination, SendMax, Sequence, OwnerNode, DestinationNode, PreviousTxnID, PreviousTxnLgrSeq
    TicketBuilder wrongBuilder{
        canonical_ACCOUNT(),
        canonical_UINT64(),
        canonical_UINT32(),
        canonical_UINT256(),
        canonical_UINT32()};
    auto wrongEntry = wrongBuilder.build(index);

    EXPECT_THROW(SpendingLimit{wrongEntry.getSle()}, std::runtime_error);
}

// 4) Verify builder throws when constructed from wrong ledger entry type.
TEST(SpendingLimitTests, BuilderThrowsOnWrongEntryType)
{
    UInt256 const index{4u};

    // Build a valid ledger entry of a different type
    TicketBuilder wrongBuilder{
        canonical_ACCOUNT(),
        canonical_UINT64(),
        canonical_UINT32(),
        canonical_UINT256(),
        canonical_UINT32()};
    auto wrongEntry = wrongBuilder.build(index);

    EXPECT_THROW(SpendingLimitBuilder{wrongEntry.getSle()}, std::runtime_error);
}

// 5) Build with only required fields and verify optional fields return nullopt.
TEST(SpendingLimitTests, OptionalFieldsReturnNullopt)
{
    UInt256 const index{3u};

    auto const ownerValue = canonical_ACCOUNT();
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();
    auto const transactionCountValue = canonical_UINT32();
    auto const ownerNodeValue = canonical_UINT64();
    auto const previousTxnIDValue = canonical_UINT256();
    auto const previousTxnLgrSeqValue = canonical_UINT32();

    SpendingLimitBuilder builder{
        ownerValue,
        limitedTransactionTypeValue,
        assetValue,
        transactionCountValue,
        ownerNodeValue,
        previousTxnIDValue,
        previousTxnLgrSeqValue
    };

    auto const entry = builder.build(index);

    // Verify optional fields are not present
    EXPECT_FALSE(entry.hasAuthorize());
    EXPECT_FALSE(entry.getAuthorize().has_value());
    EXPECT_FALSE(entry.hasTransactionSpendMax());
    EXPECT_FALSE(entry.getTransactionSpendMax().has_value());
    EXPECT_FALSE(entry.hasSpendingMaximum());
    EXPECT_FALSE(entry.getSpendingMaximum().has_value());
    EXPECT_FALSE(entry.hasSpendingTotal());
    EXPECT_FALSE(entry.getSpendingTotal().has_value());
    EXPECT_FALSE(entry.hasMaxTransactions());
    EXPECT_FALSE(entry.getMaxTransactions().has_value());
}
}
