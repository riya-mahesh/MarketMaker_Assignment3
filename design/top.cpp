// This file was generated with the help of Claude Code.
//
// HLS top level: assignment 1's MarketMaker as one hardware function.
//
// Each call handles one event (a market data message, an execution report,
// or a timer tick) and returns the orders it produced. The market maker's
// state lives in static objects, so it persists from one call to the next
// (in hardware: registers and RAMs inside the block).
#include "top.h"

#include "app/market_maker.h"

namespace {
// 8-byte words of a message that any decoder reads (bytes 0 to 55).
constexpr int kMessageWords = 7;
}  // namespace

void market_maker_top(unsigned char kind, const unsigned char message[64], unsigned char size,
                      unsigned long long now, long long credit, bool halt,
                      unsigned char orders[4][64], unsigned char order_sizes[4],
                      unsigned char* order_count, bool* book_valid, long long* bid_price,
                      long long* ask_price, long long* position, long long* cash) {
    // The cold path (volatility, credit, loss limit) runs in software
    // (software/cold_path.cpp); on a timer tick, credit and halt are its
    // results, and MarketMaker::OnTimer stores them.
    static app::DecisionLog decisions;
    static app::LatencyLog latency;
    static sim::OrderEntrySession session;
    static app::MarketMaker market_maker(session, decisions, latency);

    session.now = now;
    session.sent_count = 0;

    // Read the message 8 bytes at a time. Each read of `message` is an
    // access over the memory bus, and the bus is 64 bits wide, so one access
    // can bring in 8 bytes instead of 1. No decoder reads past byte 54, so
    // 7 words (56 bytes) hold every field. The words are kept in registers,
    // and the decoders pick each field out of them by its byte offset.
    // (`message` is 64-byte aligned in the testbench's memory; Word may
    // alias the bytes, so the compiler doesn't assume they're separate.)
    typedef std::uint64_t __attribute__((__may_alias__)) Word;
    const Word* message_words = reinterpret_cast<const Word*>(message);
    std::uint64_t words[kMessageWords];
    for (int k = 0; k < kMessageWords; ++k) {
        words[k] = message_words[k];
    }
    const sim::Bytes view(reinterpret_cast<const std::uint8_t*>(words), size);
    if (kind == kEventMarketData) {
        market_maker.OnMarketData(view);
    } else if (kind == kEventExecutionReport) {
        market_maker.OnExecutionReport(view);
    } else {
        market_maker.OnTimer(now, credit, halt);
    }

    // Write only the orders this event sent, and only their bytes. Every
    // write here is a separate access over the memory bus, so copying all
    // four 64-byte slots took ~256 writes per event even when no order was
    // sent. The rest needn't be written: the caller zeroes the outputs before
    // each call and reads only the first *order_count orders, each
    // order_sizes[i] bytes long.
    //
    // Each order is written 8 bytes per bus access (the bus is 64 bits
    // wide): a 25-byte order takes 4 writes instead of 25. The last word may
    // carry a few bytes past the order's size; the caller ignores those.
    // (Each order slot is 64-byte aligned in the testbench's memory.)
    typedef std::uint64_t __attribute__((__may_alias__)) OutWord;
    const int count = session.sent_count;
    for (int i = 0; i < count; ++i) {
        const int size_i = session.sent[i].size;
        OutWord* order_words = reinterpret_cast<OutWord*>(orders[i]);
        const int words_i = (size_i + 7) / 8;
        for (int k = 0; k < words_i; ++k) {
            std::uint64_t word = 0;
            for (int b = 0; b < 8; ++b) {
                word |= static_cast<std::uint64_t>(session.sent[i].data[8 * k + b]) << (8 * b);
            }
            order_words[k] = word;
        }
        order_sizes[i] = static_cast<unsigned char>(size_i);
    }
    *order_count = static_cast<unsigned char>(count);

    // State for the software cold path.
    const app::BookTop& top = market_maker.top();
    *book_valid = top.Valid();
    *bid_price = top.bid_price;
    *ask_price = top.ask_price;
    *position = market_maker.orders().position();
    *cash = market_maker.orders().cash();
}
