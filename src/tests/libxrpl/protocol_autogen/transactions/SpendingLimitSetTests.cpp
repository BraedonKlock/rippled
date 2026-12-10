// Auto-generated unit tests for transaction SpendingLimitSet


#include <gtest/gtest.h>

#include <protocol_autogen/TestHelpers.h>

#include <xrpl/protocol/SecretKey.h>
#include <xrpl/protocol/Seed.h>
#include <xrpl/protocol/STTx.h>
#include <xrpl/protocol_autogen/transactions/SpendingLimitSet.h>
#include <xrpl/protocol_autogen/transactions/AccountSet.h>

#include <string>

namespace xrpl::transactions {

// 1 & 4) Set fields via builder setters, build, then read them back via
// wrapper getters. After build(), validate() should succeed.
TEST(TransactionsSpendingLimitSetTests, BuilderSettersRoundTrip)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testSpendingLimitSet"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 1;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific field values
    auto const authorizeValue = canonical_ACCOUNT();
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();
    auto const transactionSpendMaxValue = canonical_NUMBER();
    auto const spendingMaximumValue = canonical_NUMBER();
    auto const maxTransactionsValue = canonical_UINT32();

    SpendingLimitSetBuilder builder{
        accountValue,
        limitedTransactionTypeValue,
        assetValue,
        sequenceValue,
        feeValue
    };

    // Set optional fields
    builder.setAuthorize(authorizeValue);
    builder.setTransactionSpendMax(transactionSpendMaxValue);
    builder.setSpendingMaximum(spendingMaximumValue);
    builder.setMaxTransactions(maxTransactionsValue);

    auto tx = builder.build(publicKey, secretKey);

    std::string reason;
    EXPECT_TRUE(tx.validate(reason)) << reason;

    // Verify signing was applied
    EXPECT_FALSE(tx.getSigningPubKey().empty());
    EXPECT_TRUE(tx.hasTxnSignature());

    // Verify common fields
    EXPECT_EQ(tx.getAccount(), accountValue);
    EXPECT_EQ(tx.getSequence(), sequenceValue);
    EXPECT_EQ(tx.getFee(), feeValue);

    // Verify required fields
    {
        auto const& expected = limitedTransactionTypeValue;
        auto const actual = tx.getLimitedTransactionType();
        expectEqualField(expected, actual, "sfLimitedTransactionType");
    }

    {
        auto const& expected = assetValue;
        auto const actual = tx.getAsset();
        expectEqualField(expected, actual, "sfAsset");
    }

    // Verify optional fields
    {
        auto const& expected = authorizeValue;
        auto const actualOpt = tx.getAuthorize();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAuthorize should be present";
        expectEqualField(expected, *actualOpt, "sfAuthorize");
        EXPECT_TRUE(tx.hasAuthorize());
    }

    {
        auto const& expected = transactionSpendMaxValue;
        auto const actualOpt = tx.getTransactionSpendMax();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfTransactionSpendMax should be present";
        expectEqualField(expected, *actualOpt, "sfTransactionSpendMax");
        EXPECT_TRUE(tx.hasTransactionSpendMax());
    }

    {
        auto const& expected = spendingMaximumValue;
        auto const actualOpt = tx.getSpendingMaximum();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfSpendingMaximum should be present";
        expectEqualField(expected, *actualOpt, "sfSpendingMaximum");
        EXPECT_TRUE(tx.hasSpendingMaximum());
    }

    {
        auto const& expected = maxTransactionsValue;
        auto const actualOpt = tx.getMaxTransactions();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfMaxTransactions should be present";
        expectEqualField(expected, *actualOpt, "sfMaxTransactions");
        EXPECT_TRUE(tx.hasMaxTransactions());
    }

}

// 2 & 4) Start from an STTx, construct a builder from it, build a new wrapper,
// and verify all fields match.
TEST(TransactionsSpendingLimitSetTests, BuilderFromStTxRoundTrip)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testSpendingLimitSetFromTx"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 2;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific field values
    auto const authorizeValue = canonical_ACCOUNT();
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();
    auto const transactionSpendMaxValue = canonical_NUMBER();
    auto const spendingMaximumValue = canonical_NUMBER();
    auto const maxTransactionsValue = canonical_UINT32();

    // Build an initial transaction
    SpendingLimitSetBuilder initialBuilder{
        accountValue,
        limitedTransactionTypeValue,
        assetValue,
        sequenceValue,
        feeValue
    };

    initialBuilder.setAuthorize(authorizeValue);
    initialBuilder.setTransactionSpendMax(transactionSpendMaxValue);
    initialBuilder.setSpendingMaximum(spendingMaximumValue);
    initialBuilder.setMaxTransactions(maxTransactionsValue);

    auto initialTx = initialBuilder.build(publicKey, secretKey);

    // Create builder from existing STTx
    SpendingLimitSetBuilder builderFromTx{initialTx.getSTTx()};

    auto rebuiltTx = builderFromTx.build(publicKey, secretKey);

    std::string reason;
    EXPECT_TRUE(rebuiltTx.validate(reason)) << reason;

    // Verify common fields
    EXPECT_EQ(rebuiltTx.getAccount(), accountValue);
    EXPECT_EQ(rebuiltTx.getSequence(), sequenceValue);
    EXPECT_EQ(rebuiltTx.getFee(), feeValue);

    // Verify required fields
    {
        auto const& expected = limitedTransactionTypeValue;
        auto const actual = rebuiltTx.getLimitedTransactionType();
        expectEqualField(expected, actual, "sfLimitedTransactionType");
    }

    {
        auto const& expected = assetValue;
        auto const actual = rebuiltTx.getAsset();
        expectEqualField(expected, actual, "sfAsset");
    }

    // Verify optional fields
    {
        auto const& expected = authorizeValue;
        auto const actualOpt = rebuiltTx.getAuthorize();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfAuthorize should be present";
        expectEqualField(expected, *actualOpt, "sfAuthorize");
    }

    {
        auto const& expected = transactionSpendMaxValue;
        auto const actualOpt = rebuiltTx.getTransactionSpendMax();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfTransactionSpendMax should be present";
        expectEqualField(expected, *actualOpt, "sfTransactionSpendMax");
    }

    {
        auto const& expected = spendingMaximumValue;
        auto const actualOpt = rebuiltTx.getSpendingMaximum();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfSpendingMaximum should be present";
        expectEqualField(expected, *actualOpt, "sfSpendingMaximum");
    }

    {
        auto const& expected = maxTransactionsValue;
        auto const actualOpt = rebuiltTx.getMaxTransactions();
        ASSERT_TRUE(actualOpt.has_value()) << "Optional field sfMaxTransactions should be present";
        expectEqualField(expected, *actualOpt, "sfMaxTransactions");
    }

}

// 3) Verify wrapper throws when constructed from wrong transaction type.
TEST(TransactionsSpendingLimitSetTests, WrapperThrowsOnWrongTxType)
{
    // Build a valid transaction of a different type
    auto const [pk, sk] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testWrongType"));
    auto const account = calcAccountID(pk);

    AccountSetBuilder wrongBuilder{account, 1, canonical_AMOUNT()};
    auto wrongTx = wrongBuilder.build(pk, sk);

    EXPECT_THROW(SpendingLimitSet{wrongTx.getSTTx()}, std::runtime_error);
}

// 4) Verify builder throws when constructed from wrong transaction type.
TEST(TransactionsSpendingLimitSetTests, BuilderThrowsOnWrongTxType)
{
    // Build a valid transaction of a different type
    auto const [pk, sk] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testWrongTypeBuilder"));
    auto const account = calcAccountID(pk);

    AccountSetBuilder wrongBuilder{account, 1, canonical_AMOUNT()};
    auto wrongTx = wrongBuilder.build(pk, sk);

    EXPECT_THROW(SpendingLimitSetBuilder{wrongTx.getSTTx()}, std::runtime_error);
}

// 5) Build with only required fields and verify optional fields return nullopt.
TEST(TransactionsSpendingLimitSetTests, OptionalFieldsReturnNullopt)
{
    // Generate a deterministic keypair for signing
    auto const [publicKey, secretKey] =
        generateKeyPair(KeyType::Secp256k1, generateSeed("testSpendingLimitSetNullopt"));

    // Common transaction fields
    auto const accountValue = calcAccountID(publicKey);
    std::uint32_t const sequenceValue = 3;
    auto const feeValue = canonical_AMOUNT();

    // Transaction-specific required field values
    auto const limitedTransactionTypeValue = canonical_UINT16();
    auto const assetValue = canonical_ISSUE();

    SpendingLimitSetBuilder builder{
        accountValue,
        limitedTransactionTypeValue,
        assetValue,
        sequenceValue,
        feeValue
    };

    // Do NOT set optional fields

    auto tx = builder.build(publicKey, secretKey);

    // Verify optional fields are not present
    EXPECT_FALSE(tx.hasAuthorize());
    EXPECT_FALSE(tx.getAuthorize().has_value());
    EXPECT_FALSE(tx.hasTransactionSpendMax());
    EXPECT_FALSE(tx.getTransactionSpendMax().has_value());
    EXPECT_FALSE(tx.hasSpendingMaximum());
    EXPECT_FALSE(tx.getSpendingMaximum().has_value());
    EXPECT_FALSE(tx.hasMaxTransactions());
    EXPECT_FALSE(tx.getMaxTransactions().has_value());
}

}
