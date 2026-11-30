// This file was generated with the help of Claude Code.
//
// The market maker: decodes the feed, prices, checks risk, and quotes.
//
// Hot path: OnMarketData and OnExecutionReport. After every message, both
// sides are re-evaluated against the current fair value and requoted if the
// desired price differs from the resting one.
//
// Cold path: runs in software (software/cold_path.cpp), which samples the
// mid, updates volatility, computes the credit, and checks the loss limit.
// OnTimer stores the credit, latches the halt, and reconciles the quote
// history.
#pragma once

#include <cstddef>
#include <cstdint>

#include "app/evaluation/latency_log.h"
#include "app/execution/decision_log.h"
#include "app/execution/orders.h"
#include "app/market_data/book.h"
#include "app/risk/risk.h"
#include "app/strategy/pricing.h"
#include "sim/messages/wire.h"
#include "sim/runtime/simulator.h"

namespace app {

class MarketMaker {
public:
    MarketMaker(sim::OrderEntrySession& session, DecisionLog& decisions, LatencyLog& latency)
        : session_(session), decisions_(decisions), latency_(latency), orders_(session, decisions) {}

    void OnMarketData(sim::Bytes bytes);
    void OnExecutionReport(sim::Bytes bytes);
    // The cold path runs in software (software/cold_path.cpp): on each
    // timer tick it passes in the credit to quote with and whether the loss
    // limit has been breached.
    void OnTimer(sim::Timestamp now, sim::Price credit, bool halt);

    const OrderManager& orders() const { return orders_; }
    // (HLS port: for the status outputs in top.cpp.)
    const BookTop& top() const { return book_.top(); }

private:
    void Requote();
    void QuoteSide(sim::Side side, sim::Price desired);
    void Reconcile(sim::Timestamp now);

    // Rare: cancels everything and stops quoting for the rest of the run.
    // Kept out of line so it doesn't bloat the quoting code.
    [[gnu::noinline]] void Halt(const char* reason);

    sim::OrderEntrySession& session_;
    DecisionLog& decisions_;
    LatencyLog& latency_;
    OrderManager orders_;
    Book book_;
    RiskGate risk_;
    // Half-spread from the software cold path, stored at each timer tick.
    // Before the first tick it is kMinCredit: what CalcCredit gives with no
    // volatility and no sampled mid yet.
    sim::Price credit_ = kMinCredit;
    std::uint64_t next_sequence_ = 1;
    bool halted_ = false;
    std::size_t reconciled_ = 0;  // quote history entries already reconciled
};

}  // namespace app
