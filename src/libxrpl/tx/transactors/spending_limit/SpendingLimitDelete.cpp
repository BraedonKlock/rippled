#include <xrpl/tx/transactors/spending_limit/SpendingLimitDelete.h>

#include <xrpl/protocol/Feature.h>

namespace xrpl {

NotTEC
SpendingLimitDelete::preflight(PreflightContext const& ctx)
{
    return tesSUCCESS;
}

TER
SpendingLimitDelete::preclaim(PreclaimContext const& ctx)
{
    return tesSUCCESS;
}

TER
SpendingLimitDelete::doApply()
{
    return tesSUCCESS;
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
    return tesSUCCESS;
}

} // namespace xrpl
