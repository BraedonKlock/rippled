#include <xrpl/tx/transactors/spending_limit/SpendingLimitSet.h>

#include <xrpl/ledger/helpers/AccountRootHelpers.h>

namespace xrpl {

NotTEC
SpendingLimitSet::preflight(PreflightContext const& ctx)
{
    if (ctx.tx.isFieldPresent(sfAuthorize))
    {
        if (ctx.tx.getAccountID(sfAccount) == ctx.tx.getAccountID(sfAuthorize))
            return temMALFORMED;
    }

    auto const limitedType = safeCast<TxType>(ctx.tx[sfLimitedTransactionType]);

    if (!TxFormats::getInstance().findByType(limitedType))
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: unknown limited transaction type.";
        return temMALFORMED;
    }

    if (limitedType == ttAMENDMENT || limitedType == ttFEE || limitedType == ttUNL_MODIFY)
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: cannot limit a pseudo-transaction.";
        return temMALFORMED;
    }

    if (limitedType == ttSPENDING_LIMIT_SET || limitedType == ttSPENDING_LIMIT_DELETE)
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: cannot limit spending limit transactions.";
        return temMALFORMED;
    }

    if (ctx.tx.isFieldPresent(sfAuthorize) &&
        !Permission::getInstance().isDelegable(Permission::txToPermissionType(limitedType), ctx.rules))
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: limited transaction type is not delegable.";
        return temMALFORMED;
    }

    auto const asset = ctx.tx[sfAsset];
    
    if (badAsset() == asset)
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: invalid asset.";
        return temBAD_CURRENCY;
    }
    
    if (!ctx.tx.isFieldPresent(sfTransactionSpendMax) &&
        !ctx.tx.isFieldPresent(sfSpendingMaximum) &&
        !ctx.tx.isFieldPresent(sfMaxTransactions))
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: no restriction specified.";
        return temMALFORMED;
    }
    
    if (auto const transactionSpendMax = ctx.tx[~sfTransactionSpendMax])
    {
        if (*transactionSpendMax <= beast::kZero)
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: invalid transaction spend max.";
            return temMALFORMED;
        }

        if (!isRepresentable(asset, *transactionSpendMax))
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: transaction spend max out of range for asset.";
            return temMALFORMED;
        }
        
        Number roundedSpendMax = *transactionSpendMax;
        roundToAsset(asset, roundedSpendMax);
        if (roundedSpendMax != *transactionSpendMax)
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: transaction spend max not exact for asset.";
            return temMALFORMED;
        }
    }

    if (auto const spendingMaximum = ctx.tx[~sfSpendingMaximum])
    {
        if (*spendingMaximum <= beast::kZero)
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: invalid spending maximum.";
            return temMALFORMED;
        }

        if (!isRepresentable(asset, *spendingMaximum))
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: spending maximum out of range for asset.";
            return temMALFORMED;
        }

        Number roundedSpendingMaximum = *spendingMaximum;
        roundToAsset(asset, roundedSpendingMaximum);
        if (roundedSpendingMaximum != *spendingMaximum)
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: spending maximum not exact for asset.";
            return temMALFORMED;
        }
    }

    if (auto const maxTransactions = ctx.tx[~sfMaxTransactions])
    {
        if (*maxTransactions == 0)
        {
            JLOG(ctx.j.debug()) << "SpendingLimitSet: invalid max transactions.";
            return temMALFORMED;
        }
    }

    return tesSUCCESS;
}

TER
SpendingLimitSet::preclaim(PreclaimContext const& ctx)
{
    auto const id = ctx.tx[sfAccount];
    auto const sle = ctx.view.read(keylet::account(id));

    if (!sle)
        return terNO_ACCOUNT;

    if (auto const idAuthorize = ctx.tx[~sfAuthorize])
    {
        auto const sleAuthorize = ctx.view.read(keylet::account(*idAuthorize));

        if (!sleAuthorize)
            return tecNO_TARGET;

        if (isPseudoAccount(sleAuthorize))
            return tecPSEUDO_ACCOUNT;
    }

    return tesSUCCESS;
}

TER
SpendingLimitSet::doApply()
{
    return tesSUCCESS;
}

bool
SpendingLimitSet::checkExtraFeatures(PreflightContext const& ctx)
{
    return !ctx.tx.isFieldPresent(sfAuthorize) || ctx.rules.enabled(featurePermissionDelegationV1_1);
}

void
SpendingLimitSet::visitInvariantEntry(bool isDelete, SLE::ConstRef before, SLE::ConstRef after)
{
    // No transaction-specific invariants yet (future work).
}

bool
SpendingLimitSet::finalizeInvariants(STTx const& tx, TER result, XRPAmount fee, ReadView const& view, beast::Journal const& j)
{
    // No transaction-specific invariants yet (future work).
    return true;
}

} // namespace xrpl
