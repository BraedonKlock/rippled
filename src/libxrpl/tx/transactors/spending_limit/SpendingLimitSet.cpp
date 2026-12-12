#include <xrpl/tx/transactors/spending_limit/SpendingLimitSet.h>

#include <xrpl/ledger/helpers/AccountRootHelpers.h>
#include <xrpl/ledger/helpers/DirectoryHelpers.h>
#include <xrpl/ledger/helpers/SpendingLimitHelpers.h>
#include <xrpl/ledger/helpers/SponsorHelpers.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/STNumber.h>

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

    if (!isLimitableTxType(limitedType))
    {
        JLOG(ctx.j.debug()) << "SpendingLimitSet: transaction type cannot be limited.";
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

      auto const asset = ctx.tx[sfAsset];

      if (asset.holds<MPTIssue>())
      {
          auto const mptID = asset.get<MPTIssue>().getMptID();
          if (!ctx.view.exists(keylet::mptokenIssuance(mptID)))
              return tecOBJECT_NOT_FOUND;
      }
      else if (!asset.native())
      {
          if (!ctx.view.exists(keylet::account(asset.getIssuer())))
              return tecNO_ISSUER;
      }

    return tesSUCCESS;
}

TER
SpendingLimitSet::doApply()
{
    auto const& sleOwner = ctx_.view().peek(keylet::account(accountID_));
    if (!sleOwner)
        return tefINTERNAL; // LCOV_EXCL_LINE

    auto const& authAccount = ctx_.tx[~sfAuthorize];
    auto const& asset = ctx_.tx[sfAsset];
    auto const& transactionType = ctx_.tx[sfLimitedTransactionType];

    auto const& txSpendMax = ctx_.tx[~sfTransactionSpendMax];
    auto const& spendingMaximum = ctx_.tx[~sfSpendingMaximum];
    auto const& maxTransactions = ctx_.tx[~sfMaxTransactions];

    auto const spendingLimitKey = authAccount
        ? keylet::spendingLimit(accountID_, *authAccount, asset, transactionType)
        : keylet::spendingLimit(accountID_, asset, transactionType);
    auto sle = ctx_.view().peek(spendingLimitKey);

    if (sle)
    {
        // Full replacement: fields absent from the transaction are removed.
        if (txSpendMax)
            sle->setFieldNumber(sfTransactionSpendMax, STNumber{sfTransactionSpendMax, *txSpendMax});
        else
            sle->makeFieldAbsent(sfTransactionSpendMax);

        if (spendingMaximum)
            sle->setFieldNumber(sfSpendingMaximum, STNumber{sfSpendingMaximum, *spendingMaximum});
        else
            sle->makeFieldAbsent(sfSpendingMaximum);

        if (maxTransactions)
            sle->setFieldU32(sfMaxTransactions, *maxTransactions);
        else
            sle->makeFieldAbsent(sfMaxTransactions);

        // A replacement is a new grant: usage starts over.
        sle->setFieldU32(sfTransactionCount, 0);
        if (spendingMaximum)
            sle->setFieldNumber(sfSpendingTotal, STNumber{sfSpendingTotal, Number(0)});
        else
            sle->makeFieldAbsent(sfSpendingTotal);

        associateAsset(*sle, asset);
        ctx_.view().update(sle);

        return tesSUCCESS;
    }

    if (auto const ret = checkReserve(
            ctx_.getApplyViewContext(),
            sleOwner,
            preFeeBalance_,
            {.ownerCountDelta = 1},
            ctx_.journal);
        !isTesSuccess(ret))
        return ret;

    sle = std::make_shared<SLE>(spendingLimitKey);
    sle->setAccountID(sfOwner, accountID_);
    if (authAccount)
        sle->setAccountID(sfAuthorize, *authAccount);
    sle->setFieldU16(sfLimitedTransactionType, transactionType);
    sle->setFieldIssue(sfAsset, STIssue{sfAsset, asset});

    if (txSpendMax)
        sle->setFieldNumber(sfTransactionSpendMax, STNumber{sfTransactionSpendMax, *txSpendMax});

    if (spendingMaximum)
    {
        sle->setFieldNumber(sfSpendingMaximum, STNumber{sfSpendingMaximum, *spendingMaximum});
        sle->setFieldNumber(sfSpendingTotal, STNumber{sfSpendingTotal, Number(0)});
    }

    if (maxTransactions)
        sle->setFieldU32(sfMaxTransactions, *maxTransactions);

    auto const page = ctx_.view().dirInsert(
        keylet::ownerDir(accountID_), spendingLimitKey, describeOwnerDir(accountID_));

    if (!page)
        return tecDIR_FULL;  // LCOV_EXCL_LINE

    (*sle)[sfOwnerNode] = *page;

    associateAsset(*sle, asset);
    ctx_.view().insert(sle);
    increaseOwnerCount(ctx_.getApplyViewContext(), sleOwner, 1, ctx_.journal);
    addSponsorToLedgerEntry(ctx_.getApplyViewContext(), sle);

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
