// This file was generated with the help of Claude Code.
//
// Fair value, volatility, and credit: the pricing half of the strategy.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "app/config.h"
#include "sim/messages/types.h"

namespace app {

// Best bid and ask of the market, excluding our own orders. A size of 0 means
// that side of the book is empty.
struct BookTop {
    sim::Price bid_price = 0;
    sim::Price ask_price = 0;
    std::uint64_t bid_size = 0;
    std::uint64_t ask_size = 0;

    bool Valid() const { return bid_size > 0 && ask_size > 0 && bid_price < ask_price; }
};

// Microprice: each side's price weighted by the *opposite* side's size, so the
// fair value leans toward the side more likely to trade next.
//
// Integer arithmetic only, so the result is exact. The division floors to
// $0.0001. Precondition: top.Valid().
//
// Assignment 1 computed (bid * ask_size + ask * bid_size) / total: two
// 64 x 64 multiplies and a 64-bit divide (__divdi3), most of the chip's
// multipliers. Since bid * ask_size = bid * total - bid * bid_size, that is
// the same as
//
//     bid + (ask - bid) * bid_size / total
//
// and, as bid is a whole number and the rest is not negative, flooring the
// second term floors the whole thing: the result is identical.
//
// The quotient is below the spread, which is below kMaxPrice < 2^21 (book
// prices are in [0, kMaxPrice)), so the divide only needs 21 quotient bits:
// a 21-step shift-and-subtract loop (long division in binary), with no
// multipliers. The spread fits in 32 bits, so the one multiply is 32 x 64.
inline sim::Price CalcMicroprice(const BookTop& top) {
    constexpr int kQuotientBits = 21;
    static_assert(kMaxPrice <= (sim::Price{1} << kQuotientBits), "spread must fit");

    const std::uint64_t total = top.bid_size + top.ask_size;
    const auto spread = static_cast<std::uint32_t>(top.ask_price - top.bid_price);
    const std::uint64_t num = static_cast<std::uint64_t>(spread) * top.bid_size;

    // num / total < 2^21, so num >> 21 < total: start the remainder there and
    // bring down num's low 21 bits one at a time, most significant first.
    std::uint64_t rem = num >> kQuotientBits;
    std::uint64_t low = num;
    std::uint32_t quotient = 0;
    for (int i = 0; i < kQuotientBits; ++i) {
        const std::uint64_t bit = (low >> (kQuotientBits - 1)) & 1;
        low <<= 1;
        rem = (rem << 1) | bit;
        quotient <<= 1;
        if (rem >= total) {
            rem -= total;
            quotient |= 1;
        }
    }
    return top.bid_price + static_cast<sim::Price>(quotient);
}

// EWMA estimate of the volatility of log returns between timer samples.
class VolatilityEstimator {
public:
    void Update(double new_mid) {
        if (last_mid_ > 0.0) {
            const double log_return = std::log(new_mid / last_mid_);
            ema_variance_ = kLambda * ema_variance_ + (1.0 - kLambda) * log_return * log_return;
        }
        last_mid_ = new_mid;
    }
    double Variance() const { return ema_variance_; }

private:
    static constexpr double kLambda = 0.94;
    double ema_variance_ = 0.0;
    double last_mid_ = 0.0;
};

// Half-spread in Price units, rounded up.
inline sim::Price CalcCredit(double variance, sim::Price sampled_mid) {
    const double credit = kCreditK * std::sqrt(variance) * static_cast<double>(sampled_mid);
    return std::max(kMinCredit, static_cast<sim::Price>(std::ceil(credit)));
}

// Rounds a quote price to the tick grid, away from fair value: bids down,
// asks up, so rounding never narrows the spread.
//
// In 32-bit signed arithmetic, which gives the same result: the input is
// fair value (below kMaxPrice) plus or minus the credit (at most about
// 2 * 14 * kMaxPrice, since a log return between two prices below kMaxPrice
// is at most ln(kMaxPrice) ~ 14), far inside +/-2^31. It can be negative, so
// it stays signed (C++ division truncates toward zero either way).
inline sim::Price RoundToTick(sim::Price price, sim::Side side) {
    const auto p = static_cast<std::int32_t>(price);
    const auto tick = static_cast<std::int32_t>(sim::kTickSize);
    if (side == sim::Side::Buy) {
        return static_cast<sim::Price>(p / tick * tick);
    }
    return static_cast<sim::Price>((p + tick - 1) / tick * tick);
}

}  // namespace app
