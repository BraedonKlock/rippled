#include <xrpl/tx/transactors/spending_limit/SpendingLimitDelete.h>

#include <xrpl/ledger/helpers/AccountRootHelpers.h>
#include <xrpl/protocol/Feature.h>

namespace xrpl {

NotTEC
SpendingLimitDelete::preflight(PreflightContext const& ctx)
{
    if (ctx.tx.isFieldPresent(sfAuthorize) && ctx.tx.getAccountID(sfAccount) == ctx.tx.getAccountID(sfAuthorize))
        return temMALFORMED;
    
    auto const asset = ctx.tx[sfAsset];
    if (badAsset() == asset)
    {
        JLOG(ctx.j.debug()) << "SpendingLimitDelete: invalid asset.";
        return temBAD_CURRENCY;
    }

    return tesSUCCESS;
}

TER
SpendingLimitDelete::preclaim(PreclaimContext const& ctx)
{
    auto const accountID = ctx.tx[sfAccount];
    
    if (!ctx.view.exists(keylet::account(accountID)))
        return terNO_ACCOUNT; // LCOV_EXCL_LINE

    auto const asset = ctx.tx[sfAsset];
    auto const transactionType = ctx.tx[sfLimitedTransactionType];
    auto const authAccount = ctx.tx[~sfAuthorize];

    auto const spendingLimitKey = authAccount
        ? keylet::spendingLimit(accountID, *authAccount, asset, transactionType)
        : keylet::spendingLimit(accountID, asset, transactionType);

    if (!ctx.view.exists(spendingLimitKey))
    {
        JLOG(ctx.j.debug()) << "SpendingLimitDelete: limit does not exist.";
        return tecNO_ENTRY;
    }

    return tesSUCCESS;
}

TER
SpendingLimitDelete::doApply()
{
    auto const authAccount = ctx_.tx[~sfAuthorize];
    auto const asset = ctx_.tx[sfAsset];
    auto const transactionType = ctx_.tx[sfLimitedTransactionType];

    auto const spendingLimitKey = authAccount
        ? keylet::spendingLimit(accountID_, *authAccount, asset, transactionType)
        : keylet::spendingLimit(accountID_, asset, transactionType);

    auto const sle = view().peek(spendingLimitKey);
    if (!sle)
        return tecINTERNAL;  // LCOV_EXCL_LINE

    return deleteSpendingLimit(view(), sle, j_);
}

bool
SpendingLimitDelete::checkExtraFeatures(PreflightContext const& ctx)
{
    return !ctx.tx.isFieldPresent(sfAuthorize) || ctx.rules.enabled(featurePermissionDelegationV1_1);
}

void
SpendingLimitDelete::visitInvariantEntry(bool isDelete, SLE::ConstRef before, SLE::ConstRef after)
{
    // No transaction-specific invariants yet (future work).
}

bool
SpendingLimitDelete::finalizeInvariants(STTx const& tx, TER result, XRPAmount fee, ReadView const& view, beast::Journal const& j)
{
    // No transaction-specific invariants yet (future work).
    return true;
}

TER
SpendingLimitDelete::deleteSpendingLimit(ApplyView& view, SLE::Ref sle, beast::Journal j)
{
    if (!sle)
        return tecINTERNAL; // LCOV_EXCL_LINE
    
    auto const owner = (*sle)[sfOwner];

    if (!view.dirRemove(keylet::ownerDir(owner), (*sle)[sfOwnerNode], sle->key(), false))
    {
        // LCOV_EXCL_START
        JLOG(j.fatal()) << "Unable to delete spending limit from owner.";
        return tefBAD_LEDGER;
        // LCOV_EXCL_STOP
    }

    auto const sleOwner = view.peek(keylet::account(owner));
    if (!sleOwner)
        return tecINTERNAL; // LCOV_EXCL_LINE
    
    decreaseOwnerCountForObject(view, sleOwner, sle, 1, j);
    
    view.erase(sle);

    return tesSUCCESS;
}

} // namespace xrpl
