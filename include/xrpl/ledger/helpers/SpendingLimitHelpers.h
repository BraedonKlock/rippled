#pragma once

#include <xrpl/protocol/TxFormats.h>

namespace xrpl {

/**
 * Whether the transaction type is allowed to be limited 
 */
bool 
isLimitableTxType(TxType txType);

} // namespace xrpl
