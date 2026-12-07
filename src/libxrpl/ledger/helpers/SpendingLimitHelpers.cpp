#include <xrpl/ledger/helpers/SpendingLimitHelpers.h>

#include <unordered_set>

namespace xrpl {

bool isLimitableTxType(TxType txType)
{
    // list of allowed limitable transaction types
    static std::unordered_set<TxType> const kLimitableTxTypes = {
        ttPAYMENT,
    };
    return kLimitableTxTypes.contains(txType);
}

} // namespace xrpl
