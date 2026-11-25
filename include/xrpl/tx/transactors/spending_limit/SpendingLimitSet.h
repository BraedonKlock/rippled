#pragma once
#include <xrpl/tx/Transactor.h>

namespace xrpl {

class SpendingLimitSet : public Transactor
{
public:
    static constexpr auto kConsequencesFactory =
       ConsequencesFactoryType::Normal;

    explicit SpendingLimitSet(ApplyContext& ctx)
        : Transactor(ctx)
    {
    }

    static NotTEC preflight(PreflightContext const& ctx);

    static TER preclaim(PreclaimContext const& ctx);

    TER doApply() override;
};

}  // namespace xrpl
