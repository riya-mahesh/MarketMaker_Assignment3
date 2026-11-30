// This file was generated with the help of Claude Code.
//
// HLS port: stands in for assignment 1's simulator.h. The app only uses
// OrderEntrySession (Send and Now), so that is all this provides. Instead of
// handing orders to the simulator, the session collects them; the top level
// (top.cpp) copies them to its outputs after each event.
#pragma once

#include <cstdint>

#include "sim/messages/order_entry.h"
#include "sim/messages/types.h"
#include "sim/messages/wire_fields.h"

namespace sim {

// The most orders one event can produce: a cancel-all sends up to four (a
// live and a pending order on each side).
constexpr int kMaxOrdersPerEvent = 4;

class OrderEntrySession {
public:
    void Send(const oe::EnterOrder& msg) { SendMessage(msg); }
    void Send(const oe::ReplaceOrder& msg) { SendMessage(msg); }
    void Send(const oe::CancelOrder& msg) { SendMessage(msg); }

    Timestamp Now() const { return now; }

    // Set by the top level before each event, read back after it.
    Timestamp now = 0;
    int sent_count = 0;
    Packet sent[kMaxOrdersPerEvent];

private:
    // (HLS port: encodes straight into the next slot, instead of encoding
    // into a temporary packet and copying it in.)
    template <typename Msg>
    void SendMessage(const Msg& msg) {
        if (sent_count < kMaxOrdersPerEvent) {
            Encode(msg, sent[sent_count]);
            ++sent_count;
        }
    }
};

}  // namespace sim
