#pragma once

#include "core/order.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

// ---------------------------------------------------------------------------
// NEON SIMD を使ったSL/TP判定ヘルパー
//
// ARM64 (Apple M1/M2/M3) では float64x2_t で2要素同時比較が可能。
// スカラーループと比べて最大2〜4倍高速（ポジション数が多い場合）。
//
// x86環境でも SSE2/AVX2 の __m128d / __m256d で同等実装可能。
// #ifdef で分岐してポータブルに保つ。
// ---------------------------------------------------------------------------

// SL/TP判定結果
struct SlTpResult {
    int64_t order_id;
    double  trigger_price;
    bool    triggered;
};

// ---------------------------------------------------------------------------
// SIMD実装: オープンポジション配列に対してBar高値/安値でSL/TP判定
// トリガーしたポジションのIDと価格を返す。
// ---------------------------------------------------------------------------
std::vector<SlTpResult> simd_check_sl_tp(
    const std::vector<Order>& open_orders,
    double bar_high,
    double bar_low);

// ---------------------------------------------------------------------------
// Tick版: bid/ask でSL/TP判定
// ---------------------------------------------------------------------------
std::vector<SlTpResult> simd_check_sl_tp_tick(
    const std::vector<Order>& open_orders,
    double bid,
    double ask);
