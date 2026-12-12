#include <test/jtx/Account.h>
#include <test/jtx/Env.h>
#include <test/jtx/amount.h>
#include <test/jtx/offer.h>
#include <test/jtx/pay.h>
#include <test/jtx/sendmax.h>
#include <test/jtx/ter.h>
#include <test/jtx/trust.h>

#include <xrpl/basics/Number.h>
#include <xrpl/beast/unit_test/suite.h>
#include <xrpl/json/json_value.h>
#include <xrpl/protocol/Asset.h>
#include <xrpl/protocol/Feature.h>
#include <xrpl/protocol/Indexes.h>
#include <xrpl/protocol/Issue.h>
#include <xrpl/protocol/SField.h>
#include <xrpl/protocol/STNumber.h>
#include <xrpl/protocol/SeqProxy.h>
#include <xrpl/protocol/TER.h>
#include <xrpl/protocol/TxFormats.h>
#include <xrpl/protocol/jss.h>

#include <cstdint>

namespace xrpl::test {

// Spending Limits tests that need a full server.
// Everything else is in the gtest file src/tests/libxrpl/tx/SpendingLimit.cpp;
// the gtest server can't place offers (TestServiceRegistry has no OrderBookDB).
class SpendingLimit_test : public beast::unit_test::Suite
{
    // alice pays bob in usd but spends xrp through carol's offer:
    // the xrp limit counts the xrp actually consumed, not SendMax
    void
    testCrossCurrencyPayment()
    {
        testcase("cross currency payment");
        using namespace jtx;

        Env env{*this};
        BEAST_EXPECT(env.enabled(featureSpendingLimits));

        Account const alice("alice");
        Account const bob("bob");
        Account const carol("carol");  // liquidity provider
        Account const gw("gateway");
        auto const usd = gw["USD"];
        env.fund(XRP(10000), alice, bob, carol, gw);
        env.close();

        auto const fee = drops(env.current()->fees().base);

        // bob and carol trust the gateway, alice holds no usd
        env(trust(bob, usd(1000)));
        env(trust(carol, usd(1000)));
        env.close();

        env(pay(gw, carol, usd(200)));
        env.close();

        // carol sells 100 usd for 100 xrp: exactly 1 xrp per usd
        auto const offerKey = keylet::offer(carol.id(), SeqProxy::rawSequence(env.seq(carol)));
        env(offer(carol, XRP(100), usd(100)));
        env.close();
        BEAST_EXPECT(env.le(offerKey));

        // alice: at most 10 xrp per payment, 100 xrp in total
        {
            json::Value tx;
            tx[jss::TransactionType] = jss::SpendingLimitSet;
            tx[jss::Account] = alice.human();
            tx[sfLimitedTransactionType.jsonName] = static_cast<std::uint32_t>(ttPAYMENT);
            tx[sfAsset.jsonName] = toJson(Asset{xrpIssue()});
            tx[sfTransactionSpendMax] = Number{10'000'000};  // 10 xrp in drops
            tx[sfSpendingMaximum] = Number{100'000'000};     // 100 xrp in drops
            env(tx, Ter(tesSUCCESS));
            env.close();
        }

        auto const limitKey = keylet::spendingLimit(alice.id(), Asset{xrpIssue()}, ttPAYMENT);

        //----------------------------------------------------------------------
        // within the limit: 5 usd costs 5 xrp, SendMax (50 xrp) is above the cap
        //----------------------------------------------------------------------
        {
            auto const aliceXrp = env.balance(alice);

            env(pay(alice, bob, usd(5)), Sendmax(XRP(50)), Ter(tesSUCCESS));
            env.close();

            // alice paid the xrp the offer consumed, plus the fee
            BEAST_EXPECT(env.balance(alice) == aliceXrp - XRP(5) - fee);
            BEAST_EXPECT(env.balance(bob, usd) == usd(5));

            // the usd came out of carol's offer
            auto const offer = env.le(offerKey);
            if (BEAST_EXPECT(offer))
            {
                BEAST_EXPECT(offer->at(sfTakerPays) == XRP(95));
                BEAST_EXPECT(offer->at(sfTakerGets) == usd(95));
            }

            // the total counts the 5 xrp consumed, not SendMax and not the fee
            auto const sle = env.le(limitKey);
            if (BEAST_EXPECT(sle))
            {
                BEAST_EXPECT(Number(sle->at(sfSpendingTotal)) == Number{5'000'000});
                BEAST_EXPECT(sle->getFieldU32(sfTransactionCount) == 1);
            }
        }

        //----------------------------------------------------------------------
        // over the limit: 20 usd would cost 20 xrp
        //----------------------------------------------------------------------
        auto const aliceXrp = env.balance(alice);
        auto const bobUsd = env.balance(bob, usd);
        auto const carolXrp = env.balance(carol);
        auto const carolUsd = env.balance(carol, usd);
        auto const offerBefore = env.le(offerKey);
        if (!BEAST_EXPECT(offerBefore))
            return;
        auto const takerPaysBefore = offerBefore->at(sfTakerPays);
        auto const takerGetsBefore = offerBefore->at(sfTakerGets);

        // the offer has 95 usd left and alice has the xrp, so only the limit stops it
        env(pay(alice, bob, usd(20)), Sendmax(XRP(25)), Ter(tecLIMIT_EXCEEDED));
        env.close();

        // alice only paid the fee
        BEAST_EXPECT(env.balance(alice) == aliceXrp - fee);

        // bob got nothing
        BEAST_EXPECT(env.balance(bob, usd) == bobUsd);

        // carol and her offer are unchanged
        BEAST_EXPECT(env.balance(carol) == carolXrp);
        BEAST_EXPECT(env.balance(carol, usd) == carolUsd);
        auto const offerAfter = env.le(offerKey);
        if (BEAST_EXPECT(offerAfter))
        {
            BEAST_EXPECT(offerAfter->at(sfTakerPays) == takerPaysBefore);
            BEAST_EXPECT(offerAfter->at(sfTakerGets) == takerGetsBefore);
        }

        // the limit's usage is unchanged
        auto const sle = env.le(limitKey);
        if (BEAST_EXPECT(sle))
        {
            BEAST_EXPECT(Number(sle->at(sfSpendingTotal)) == Number{5'000'000});
            BEAST_EXPECT(sle->getFieldU32(sfTransactionCount) == 1);
        }
    }

public:
    void
    run() override
    {
        testCrossCurrencyPayment();
    }
};

BEAST_DEFINE_TESTSUITE(SpendingLimit, app, xrpl);

}  // namespace xrpl::test
