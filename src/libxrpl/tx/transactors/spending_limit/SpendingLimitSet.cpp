#include <xrpl/tx/transactors/spending_limit/SpendingLimitSet.h>

namespace xrpl {

NotTEC
SpendingLimitSet::preflight(PreflightContext const& ctx)
{
    if (ctx.tx.isFieldPresent(sfAuthorize))
    {
        if (ctx.tx.getAccountID(sfAccount) == ctx.tx.getAccountID(sfAuthorize))
            return temMALFORMED;
    }

    //LimitedTransactionType: reject unknown types, pseudo-transactions and SpendingLimitSet itself. 
    //With Authorize, also reject types that can't be delegated
  
    // Asset: reject badCurrency
    
    // LimitAmount: if present, its asset must match Asset, using amount.asset() != asset. Return temBAD_AMOUNT if they differ

    if (ctx.tx.isFieldPresent(sfLimitAmount))
    {
        if (ctx.tx.getFieldAmount(sfLimitAmount) <= beast::kZero)
            return temBAD_AMOUNT;
    }
    
    if (ctx.tx.isFieldPresent(sfMaxTransactions))
    {
        if (ctx.tx[sfMaxTransactions] == 0)
            return temBAD_AMOUNT;
    }

    return tesSUCCESS;
}

TER
SpendingLimitSet::preclaim(PreclaimContext const& ctx)
{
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
