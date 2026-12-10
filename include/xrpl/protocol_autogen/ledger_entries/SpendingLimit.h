// This file is auto-generated. Do not edit.
#pragma once

#include <xrpl/protocol/STLedgerEntry.h>
#include <xrpl/protocol/STParsedJSON.h>
#include <xrpl/protocol/jss.h>
#include <xrpl/protocol_autogen/LedgerEntryBase.h>
#include <xrpl/protocol_autogen/LedgerEntryBuilderBase.h>
#include <xrpl/json/json_value.h>

#include <stdexcept>
#include <optional>

namespace xrpl::ledger_entries {

class SpendingLimitBuilder;

/**
 * @brief Ledger Entry: SpendingLimit
 *
 * Type: ltSPENDING_LIMIT (0x0077)
 * RPC Name: spending_limit
 *
 * Immutable wrapper around SLE providing type-safe field access.
 * Use SpendingLimitBuilder to construct new ledger entries.
 */
class SpendingLimit : public LedgerEntryBase
{
public:
    static constexpr LedgerEntryType entryType = ltSPENDING_LIMIT;

    /**
     * @brief Construct a SpendingLimit ledger entry wrapper from an existing SLE object.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    explicit SpendingLimit(SLE::const_pointer sle)
        : LedgerEntryBase(std::move(sle))
    {
        // Verify ledger entry type
        if (sle_->getType() != entryType)
        {
            throw std::runtime_error("Invalid ledger entry type for SpendingLimit");
        }
    }

    // Ledger entry-specific field getters

    /**
     * @brief Get sfOwner (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_ACCOUNT::type::value_type
    getOwner() const
    {
        return this->sle_->at(sfOwner);
    }

    /**
     * @brief Get sfAuthorize (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_ACCOUNT::type::value_type>
    getAuthorize() const
    {
        if (hasAuthorize())
            return this->sle_->at(sfAuthorize);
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
        return this->sle_->isFieldPresent(sfAuthorize);
    }

    /**
     * @brief Get sfLimitedTransactionType (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT16::type::value_type
    getLimitedTransactionType() const
    {
        return this->sle_->at(sfLimitedTransactionType);
    }

    /**
     * @brief Get sfAsset (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_ISSUE::type::value_type
    getAsset() const
    {
        return this->sle_->at(sfAsset);
    }

    /**
     * @brief Get sfTransactionSpendMax (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_NUMBER::type::value_type>
    getTransactionSpendMax() const
    {
        if (hasTransactionSpendMax())
            return this->sle_->at(sfTransactionSpendMax);
        return std::nullopt;
    }

    /**
     * @brief Check if sfTransactionSpendMax is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasTransactionSpendMax() const
    {
        return this->sle_->isFieldPresent(sfTransactionSpendMax);
    }

    /**
     * @brief Get sfSpendingMaximum (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_NUMBER::type::value_type>
    getSpendingMaximum() const
    {
        if (hasSpendingMaximum())
            return this->sle_->at(sfSpendingMaximum);
        return std::nullopt;
    }

    /**
     * @brief Check if sfSpendingMaximum is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasSpendingMaximum() const
    {
        return this->sle_->isFieldPresent(sfSpendingMaximum);
    }

    /**
     * @brief Get sfSpendingTotal (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_NUMBER::type::value_type>
    getSpendingTotal() const
    {
        if (hasSpendingTotal())
            return this->sle_->at(sfSpendingTotal);
        return std::nullopt;
    }

    /**
     * @brief Check if sfSpendingTotal is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasSpendingTotal() const
    {
        return this->sle_->isFieldPresent(sfSpendingTotal);
    }

    /**
     * @brief Get sfMaxTransactions (SoeOptional)
     * @return The field value, or std::nullopt if not present.
     */
    [[nodiscard]]
    protocol_autogen::Optional<SF_UINT32::type::value_type>
    getMaxTransactions() const
    {
        if (hasMaxTransactions())
            return this->sle_->at(sfMaxTransactions);
        return std::nullopt;
    }

    /**
     * @brief Check if sfMaxTransactions is present.
     * @return True if the field is present, false otherwise.
     */
    [[nodiscard]]
    bool
    hasMaxTransactions() const
    {
        return this->sle_->isFieldPresent(sfMaxTransactions);
    }

    /**
     * @brief Get sfTransactionCount (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT32::type::value_type
    getTransactionCount() const
    {
        return this->sle_->at(sfTransactionCount);
    }

    /**
     * @brief Get sfOwnerNode (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT64::type::value_type
    getOwnerNode() const
    {
        return this->sle_->at(sfOwnerNode);
    }

    /**
     * @brief Get sfPreviousTxnID (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT256::type::value_type
    getPreviousTxnID() const
    {
        return this->sle_->at(sfPreviousTxnID);
    }

    /**
     * @brief Get sfPreviousTxnLgrSeq (SoeRequired)
     * @return The field value.
     */
    [[nodiscard]]
    SF_UINT32::type::value_type
    getPreviousTxnLgrSeq() const
    {
        return this->sle_->at(sfPreviousTxnLgrSeq);
    }
};

/**
 * @brief Builder for SpendingLimit ledger entries.
 *
 * Provides a fluent interface for constructing ledger entries with method chaining.
 * Uses STObject internally for flexible ledger entry construction.
 * Inherits common field setters from LedgerEntryBuilderBase.
 */
class SpendingLimitBuilder : public LedgerEntryBuilderBase<SpendingLimitBuilder>
{
public:
    /**
     * @brief Construct a new SpendingLimitBuilder with required fields.
     * @param owner The sfOwner field value.
     * @param limitedTransactionType The sfLimitedTransactionType field value.
     * @param asset The sfAsset field value.
     * @param transactionCount The sfTransactionCount field value.
     * @param ownerNode The sfOwnerNode field value.
     * @param previousTxnID The sfPreviousTxnID field value.
     * @param previousTxnLgrSeq The sfPreviousTxnLgrSeq field value.
     */
    SpendingLimitBuilder(std::decay_t<typename SF_ACCOUNT::type::value_type> const& owner,std::decay_t<typename SF_UINT16::type::value_type> const& limitedTransactionType,std::decay_t<typename SF_ISSUE::type::value_type> const& asset,std::decay_t<typename SF_UINT32::type::value_type> const& transactionCount,std::decay_t<typename SF_UINT64::type::value_type> const& ownerNode,std::decay_t<typename SF_UINT256::type::value_type> const& previousTxnID,std::decay_t<typename SF_UINT32::type::value_type> const& previousTxnLgrSeq)
        : LedgerEntryBuilderBase<SpendingLimitBuilder>(ltSPENDING_LIMIT)
    {
        setOwner(owner);
        setLimitedTransactionType(limitedTransactionType);
        setAsset(asset);
        setTransactionCount(transactionCount);
        setOwnerNode(ownerNode);
        setPreviousTxnID(previousTxnID);
        setPreviousTxnLgrSeq(previousTxnLgrSeq);
    }

    /**
     * @brief Construct a SpendingLimitBuilder from an existing SLE object.
     * @param sle The existing ledger entry to copy from.
     * @throws std::runtime_error if the ledger entry type doesn't match.
     */
    SpendingLimitBuilder(SLE::const_pointer sle)
    {
        if (sle->at(sfLedgerEntryType) != ltSPENDING_LIMIT)
        {
            throw std::runtime_error("Invalid ledger entry type for SpendingLimit");
        }
        object_ = *sle;
    }

    /**
     * @brief Ledger entry-specific field setters
     */

    /**
     * @brief Set sfOwner (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setOwner(std::decay_t<typename SF_ACCOUNT::type::value_type> const& value)
    {
        object_[sfOwner] = value;
        return *this;
    }

    /**
     * @brief Set sfAuthorize (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setAuthorize(std::decay_t<typename SF_ACCOUNT::type::value_type> const& value)
    {
        object_[sfAuthorize] = value;
        return *this;
    }

    /**
     * @brief Set sfLimitedTransactionType (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setLimitedTransactionType(std::decay_t<typename SF_UINT16::type::value_type> const& value)
    {
        object_[sfLimitedTransactionType] = value;
        return *this;
    }

    /**
     * @brief Set sfAsset (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setAsset(std::decay_t<typename SF_ISSUE::type::value_type> const& value)
    {
        object_[sfAsset] = STIssue(sfAsset, value);
        return *this;
    }

    /**
     * @brief Set sfTransactionSpendMax (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setTransactionSpendMax(std::decay_t<typename SF_NUMBER::type::value_type> const& value)
    {
        object_[sfTransactionSpendMax] = value;
        return *this;
    }

    /**
     * @brief Set sfSpendingMaximum (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setSpendingMaximum(std::decay_t<typename SF_NUMBER::type::value_type> const& value)
    {
        object_[sfSpendingMaximum] = value;
        return *this;
    }

    /**
     * @brief Set sfSpendingTotal (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setSpendingTotal(std::decay_t<typename SF_NUMBER::type::value_type> const& value)
    {
        object_[sfSpendingTotal] = value;
        return *this;
    }

    /**
     * @brief Set sfMaxTransactions (SoeOptional)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setMaxTransactions(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfMaxTransactions] = value;
        return *this;
    }

    /**
     * @brief Set sfTransactionCount (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setTransactionCount(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfTransactionCount] = value;
        return *this;
    }

    /**
     * @brief Set sfOwnerNode (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setOwnerNode(std::decay_t<typename SF_UINT64::type::value_type> const& value)
    {
        object_[sfOwnerNode] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnID (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setPreviousTxnID(std::decay_t<typename SF_UINT256::type::value_type> const& value)
    {
        object_[sfPreviousTxnID] = value;
        return *this;
    }

    /**
     * @brief Set sfPreviousTxnLgrSeq (SoeRequired)
     * @return Reference to this builder for method chaining.
     */
    SpendingLimitBuilder&
    setPreviousTxnLgrSeq(std::decay_t<typename SF_UINT32::type::value_type> const& value)
    {
        object_[sfPreviousTxnLgrSeq] = value;
        return *this;
    }

    /**
     * @brief Build and return the completed SpendingLimit wrapper.
     * @param index The ledger entry index.
     * @return The constructed ledger entry wrapper.
     */
    SpendingLimit
    build(UInt256 const& index)
    {
        return SpendingLimit{std::make_shared<SLE>(std::move(object_), index)};
    }
};

}  // namespace xrpl::ledger_entries
