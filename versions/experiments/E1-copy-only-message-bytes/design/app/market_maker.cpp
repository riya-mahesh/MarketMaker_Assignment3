// This file was generated with the help of Claude Code.

#include "app/market_maker.h"

#include "sim/messages/execution_report.h"
#include "sim/messages/market_data.h"
#include "sim/messages/wire.h"

namespace app {

namespace md = sim::md;
namespace oe = sim::oe;

void MarketMaker::OnMarketData(sim::Bytes bytes) {
    const auto header = sim::Decode<md::Header>(bytes.first(sizeof(md::Header)));
    if (header.sequence != next_sequence_) {
        risk_.LatchSequenceGap();
    }
    next_sequence_ = header.sequence + 1;

    switch (header.type) {
        case md::MsgType::AddOrder:
            book_.Apply(sim::Decode<md::AddOrder>(bytes));
            break;
        case md::MsgType::OrderExecuted:
            book_.Apply(sim::Decode<md::OrderExecuted>(bytes));
            break;
        case md::MsgType::OrderCancel:
            book_.Apply(sim::Decode<md::OrderCancel>(bytes));
            break;
        case md::MsgType::OrderDelete:
            book_.Apply(sim::Decode<md::OrderDelete>(bytes));
            break;
        case md::MsgType::OrderReplace:
            book_.Apply(sim::Decode<md::OrderReplace>(bytes));
            break;
    }

    Requote();
    latency_.Record(sim::DeliveryKind::MarketData, header.sequence);
}

void MarketMaker::OnExecutionReport(sim::Bytes bytes) {
    const auto header = sim::Decode<oe::ReportHeader>(bytes.first(sizeof(oe::ReportHeader)));
    switch (header.type) {
        case oe::OutboundType::Accepted: {
            const auto msg = sim::Decode<oe::Accepted>(bytes);
            orders_.OnAccepted(msg);
            book_.MarkOwn(msg.order_ref);
            break;
        }
        case oe::OutboundType::Replaced: {
            const auto msg = sim::Decode<oe::Replaced>(bytes);
            orders_.OnReplaced(msg);
            book_.MarkOwn(msg.order_ref);
            break;
        }
        case oe::OutboundType::Executed:
            orders_.OnExecuted(sim::Decode<oe::Executed>(bytes));
            break;
        case oe::OutboundType::Rejected:
            orders_.OnRejected(sim::Decode<oe::Rejected>(bytes));
            break;
        case oe::OutboundType::Canceled:
            orders_.OnCanceled(sim::Decode<oe::Canceled>(bytes));
            break;
    }

    Requote();
    latency_.Record(sim::DeliveryKind::ExecutionReport, header.sequence);
}

void MarketMaker::Requote() {
    // (HLS port: return codes instead of exceptions; same decisions.)
    if (const char* reason = risk_.StandingViolation()) {
        if (!halted_) {
            Halt(reason);
        }
        return;
    }
    const BookTop top = book_.top();
    if (RiskGate::BookInvalid(top)) {
        // BookInvalid: skip this tick; resting quotes stay.
        return;
    }

    const sim::Price fair_value = CalcMicroprice(top);
    // The credit from the latest timer tick (computed by the software cold
    // path from the latest volatility estimate).
    const sim::Price credit = credit_;

    QuoteSide(sim::Side::Buy, RoundToTick(fair_value - credit, sim::Side::Buy));
    QuoteSide(sim::Side::Sell, RoundToTick(fair_value + credit, sim::Side::Sell));
}

void MarketMaker::QuoteSide(sim::Side side, sim::Price desired) {
    if (RiskGate::PositionBreached(side, orders_.position())) {
        // This side is blocked; the other side still quotes.
        return;
    }

    const Quote& q = orders_.quote(side);
    if (q.pending || (q.live && q.price == desired)) {
        return;
    }
    orders_.SendQuote(side, desired, kQuoteShares);
}

void MarketMaker::OnTimer(sim::Timestamp now, sim::Price credit, bool halt) {
    // The software cold path sampled the mid, updated volatility, computed
    // the credit, and checked the loss limit; the chip just stores the result.
    credit_ = credit;
    if (halt) {
        risk_.LatchLossLimit();
    }
    if (risk_.Halted() && !halted_) {
        Halt("loss limit breached");
    }

    // (Assignment 1 reconciled the quote history here. Its only output was
    // a note in the decision log, which does nothing in hardware, so it and
    // the history are gone: they cost a RAM, a 64-bit % 100, and cycles on
    // every quote and every timer tick, and changed no order.)
    latency_.Record(sim::DeliveryKind::Timer, now);
}

void MarketMaker::Halt(const char* reason) {
    halted_ = true;
    decisions_.Note(session_.Now(), reason);
    orders_.CancelAll();
}

}  // namespace app
