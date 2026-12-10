#pragma once

#include <xrpl/beast/utility/Journal.h>
#include <xrpl/ledger/ApplyView.h>
#include <xrpl/ledger/ReadView.h>
#include <xrpl/ledger/entries/SLEBase.h>
#include <xrpl/protocol/AccountID.h>
#include <xrpl/protocol/Asset.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/LedgerFormats.h>

#include <cstdint>

namespace xrpl {

template <typename ViewT>
class SpendingLimitEntry : public SLEBase<ViewT, ltSPENDING_LIMIT>
{
public:
    using Base = SLEBase<ViewT, ltSPENDING_LIMIT>;

    // Inherit base constructors: adopt an existing SLE, or resolve one from a
    // Keylet against the view.
    using Base::Base;

    // Account-level limit: applies when the owner submits directly.
    explicit SpendingLimitEntry(
        AccountID const& account,
        Asset const& asset,
        std::uint16_t transactionType,
        Base::ViewRefType view,
        beast::Journal j = beast::Journal{beast::Journal::getNullSink()})
        : Base(keylet::spendingLimit(account, asset, transactionType), view, j)
    {
    }

    // Delegate-specific limit: applies when authorizedAccount submits for the owner.
    explicit SpendingLimitEntry(
        AccountID const& account,
        AccountID const& authorizedAccount,
        Asset const& asset,
        std::uint16_t transactionType,
        Base::ViewRefType view,
        beast::Journal j = beast::Journal{beast::Journal::getNullSink()})
        : Base(keylet::spendingLimit(account, authorizedAccount, asset, transactionType), view, j)
    {
    }
};

using SpendingLimitEntryR = SpendingLimitEntry<ReadView>;
using SpendingLimitEntryW = SpendingLimitEntry<ApplyView>;

}  // namespace xrpl
