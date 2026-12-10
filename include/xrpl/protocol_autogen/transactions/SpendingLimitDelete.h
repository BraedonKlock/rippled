// This file is auto-generated. Do not edit.
#pragma once

#include <xrpl/protocol/STTx.h>
#include <xrpl/protocol/STParsedJSON.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/protocol_autogen/TransactionBase.h>
#include <xrpl/protocol_autogen/TransactionBuilderBase.h>
#include <xrpl/json/json_value.h>

#include <stdexcept>
#include <optional>

namespace xrpl::transactions {

class SpendingLimitDeleteBuilder;

/**
 * @brief Transaction: SpendingLimitDelete
 *
 * Type: ttSPENDING_LIMIT_DELETE (98)
 * Delegable: Delegation::NotDelegable
 * Amendment: featureSpendingLimits
 * Privileges: Privilege::NoPriv
 *
 * Immutable wrapper around STTx providing type-safe field access.
 * Use SpendingLimitDeleteBuilder to construct new transactions.
 */
class SpendingLimitDelete : public TransactionBase
{
public:
    static constexpr xrpl::TxType txType = ttSPENDING_LIMIT_DELETE;

    /**
     * @brief Construct a SpendingLimitDelete transaction wrapper from an existing STTx object.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    explicit SpendingLimitDelete(std::shared_ptr<STTx const> tx)
        : TransactionBase(std::move(tx))
    {
        // Verify transaction type
        if (tx_->getTxnType() != txType)
        {
            throw std::runtime_error("Invalid transaction type for SpendingLimitDelete");
        }
    }

    // Transaction-specific field getters

    /**
     * @brief Get sfAuthorize (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_ACCOUNT::type::value_type>
    getAuthorize() const
    {
        if (hasAuthorize())
        {
            return this->tx_->at(sfAuthorize);
        }
        return std::nullopt;
    }

    /**
     * @brief Check if sfAuthorize is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasAuthorize() const
    {
        return this->tx_->isFieldPresent(sfAuthorize);
    }

    /**
     * @brief Get sfLimitedTransactionType (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT16::type::value_type
    getLimitedTransactionType() const
    {
        return this->tx_->at(sfLimitedTransactionType);
    }

    /**
     * @brief Get sfAsset (SoeRequired)
     * @note This field supports MPT (Multi-Purpose Token) amounts.
     * @return The field value.
     */
    [[nodiscard]]
    SF_ISSUE::type::value_type
    getAsset() const
    {
        return this->tx_->at(sfAsset);
    }
};

/**
 * @brief Builder for SpendingLimitDelete transactions.
 *
 * Provides a fluent interface for constructing transactions with method chaining.
 * Uses STObject internally for flexible transaction construction.
 * Inherits common field setters from TransactionBuilderBase.
 */
class SpendingLimitDeleteBuilder : public TransactionBuilderBase<SpendingLimitDeleteBuilder>
{
public:
    /**
     * @brief Construct a new SpendingLimitDeleteBuilder with required fields.
     * @param account The account initiating the transaction.
     * @param limitedTransactionType The sfLimitedTransactionType field value.
     * @param asset The sfAsset field value.
     * @param sequence Optional sequence number for the transaction.
     * @param fee Optional fee for the transaction.
     */
    SpendingLimitDeleteBuilder(SF_ACCOUNT::type::value_type account,
                     std::decay_t<typename SF_UINT16::type::value_type> const& limitedTransactionType,                     std::decay_t<typename SF_ISSUE::type::value_type> const& asset,                    std::optional<SF_UINT32::type::value_type> sequence = std::nullopt,
                    std::optional<SF_AMOUNT::type::value_type> fee = std::nullopt
)
        : TransactionBuilderBase<SpendingLimitDeleteBuilder>(ttSPENDING_LIMIT_DELETE, account, sequence, fee)
    {
        setLimitedTransactionType(limitedTransactionType);
        setAsset(asset);
    }

    /**
     * @brief Construct a SpendingLimitDeleteBuilder from an existing STTx object.
     * @param tx The existing transaction to copy from.
     * @throws std::runtime_error if the transaction type doesn't match.
     */
    SpendingLimitDeleteBuilder(std::shared_ptr<STTx const> tx)
    {
        if (tx->getTxnType() != ttSPENDING_LIMIT_DELETE)
        {
            throw std::runtime_error("Invalid transaction type for SpendingLimitDeleteBuilder");
        }
        object_ = *tx;
    }

    /**
     * @brief Transaction-specific field setters
     */

    /**
     * @brief Set sfAuthorize (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitDeleteBuilder&
    setAuthorize(std::decay_t<typename SF_ACCOUNT::type::value_type> const& value)
    {
        object_[sfAuthorize] = value;
        return *this;
    }

    /**
     * @brief Set sfLimitedTransactionType (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitDeleteBuilder&
    setLimitedTransactionType(std::decay_t<typename SF_UINT16::type::value_type> const& value)
    {
        object_[sfLimitedTransactionType] = value;
        return *this;
    }

    /**
     * @brief Set sfAsset (SoeRequired)
     * @note This field supports MPT (Multi-Purpose Token) amounts.
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitDeleteBuilder&
    setAsset(std::decay_t<typename SF_ISSUE::type::value_type> const& value)
    {
        object_[sfAsset] = STIssue(sfAsset, value);
        return *this;
    }

    /**
     * @brief Build and return the SpendingLimitDelete wrapper.
     * @param publicKey The public key for signing.
     * @param secretKey The secret key for signing.
     * @return The constructed transaction wrapper.
     */
    SpendingLimitDelete
    build(PublicKey const& publicKey, SecretKey const& secretKey)
    {
        sign(publicKey, secretKey);
        return SpendingLimitDelete{std::make_shared<STTx>(std::move(object_))};
    }
};

}  // namespace xrpl::transactions
