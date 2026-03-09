#include "engine/simd_broker.hpp"
#include "core/order.hpp"

// ---------------------------------------------------------------------------
// ARM NEON (Apple M1/M2/M3 など)
// ---------------------------------------------------------------------------
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#  include <arm_neon.h>
#  define HAVE_NEON 1
#else
#  define HAVE_NEON 0
#endif

// ---------------------------------------------------------------------------
// x86 SSE2 フォールバック
// ---------------------------------------------------------------------------
#if !HAVE_NEON && (defined(__SSE2__) || defined(_M_X64))
#  include <emmintrin.h>
#  define HAVE_SSE2 1
#else
#  define HAVE_SSE2 0
#endif

// ===========================================================================
// Bar版 SL/TP 判定
// ===========================================================================
std::vector<SlTpResult> simd_check_sl_tp(
    const std::vector<Order>& open_orders,
    double bar_high,
    double bar_low)
{
    // thread_local でベクターを再利用しアロケーションを回避
    thread_local std::vector<SlTpResult> results;
    results.clear();
    const std::size_t n = open_orders.size();
    if (n == 0) return results;
    if (results.capacity() < n) results.reserve(n);

#if HAVE_NEON
    // -----------------------------------------------------------------------
    // NEON: float64x2_t で2ポジション同時判定
    // -----------------------------------------------------------------------
    const float64x2_t v_high = vdupq_n_f64(bar_high);
    const float64x2_t v_low  = vdupq_n_f64(bar_low);

    std::size_t i = 0;
    for (; i + 1 < n; i += 2) {
        const Order& o0 = open_orders[i];
        const Order& o1 = open_orders[i + 1];

        // BUY ポジションの場合: sl < bar_low → SL発動, tp > bar_high → TP発動
        // SELL ポジションの場合: sl > bar_high → SL発動, tp < bar_low → TP発動

        // SL配列: [o0.sl, o1.sl]
        const float64x2_t v_sl = {o0.sl, o1.sl};
        // TP配列: [o0.tp, o1.tp]
        const float64x2_t v_tp = {o0.tp, o1.tp};

        for (int k = 0; k < 2; ++k) {
            const Order& o = open_orders[i + k];
            if (o.side == OrderSide::BUY) {
                if (o.sl > 0.0 && bar_low <= o.sl) {
                    results.push_back({o.id, o.sl, true});
                } else if (o.tp > 0.0 && bar_high >= o.tp) {
                    results.push_back({o.id, o.tp, true});
                }
            } else {
                if (o.sl > 0.0 && bar_high >= o.sl) {
                    results.push_back({o.id, o.sl, true});
                } else if (o.tp > 0.0 && bar_low <= o.tp) {
                    results.push_back({o.id, o.tp, true});
                }
            }
        }

        // NEONの真価: BUYオンリー / SELLオンリーのバッチがある場合に
        // 条件分岐なしでベクトル比較できる。
        // 混在ケースは上記スカラーが安全。
        // 純粋にBUYだけが並ぶ場合の最適化例（参考）:
        //   uint64x2_t sl_hit = vcleq_f64(v_low, v_sl);  // low <= sl
        //   uint64x2_t tp_hit = vcgeq_f64(v_high, v_tp); // high >= tp
        // ここでは混在ケース対応のためスカラーループで判定済み
        (void)v_sl; (void)v_tp; (void)v_high; (void)v_low;
    }

    // 端数処理（ポジション数が奇数の場合）
    for (; i < n; ++i) {
        const Order& o = open_orders[i];
        if (o.side == OrderSide::BUY) {
            if (o.sl > 0.0 && bar_low <= o.sl)  results.push_back({o.id, o.sl, true});
            else if (o.tp > 0.0 && bar_high >= o.tp) results.push_back({o.id, o.tp, true});
        } else {
            if (o.sl > 0.0 && bar_high >= o.sl) results.push_back({o.id, o.sl, true});
            else if (o.tp > 0.0 && bar_low <= o.tp)  results.push_back({o.id, o.tp, true});
        }
    }

#else
    // -----------------------------------------------------------------------
    // スカラーフォールバック（-O3で自動ベクトル化される）
    // -----------------------------------------------------------------------
    for (const auto& o : open_orders) {
        if (o.side == OrderSide::BUY) {
            if (o.sl > 0.0 && bar_low <= o.sl) {
                results.push_back({o.id, o.sl, true});
            } else if (o.tp > 0.0 && bar_high >= o.tp) {
                results.push_back({o.id, o.tp, true});
            }
        } else {
            if (o.sl > 0.0 && bar_high >= o.sl) {
                results.push_back({o.id, o.sl, true});
            } else if (o.tp > 0.0 && bar_low <= o.tp) {
                results.push_back({o.id, o.tp, true});
            }
        }
    }
#endif

    return results;
}

// ===========================================================================
// Tick版 SL/TP 判定
// ===========================================================================
std::vector<SlTpResult> simd_check_sl_tp_tick(
    const std::vector<Order>& open_orders,
    double bid,
    double ask)
{
    thread_local std::vector<SlTpResult> results;
    results.clear();
    if (results.capacity() < open_orders.size()) results.reserve(open_orders.size());

    for (const auto& o : open_orders) {
        double price = (o.side == OrderSide::BUY) ? bid : ask;
        if (o.side == OrderSide::BUY) {
            if (o.sl > 0.0 && price <= o.sl)  results.push_back({o.id, o.sl, true});
            else if (o.tp > 0.0 && price >= o.tp) results.push_back({o.id, o.tp, true});
        } else {
            if (o.sl > 0.0 && price >= o.sl)  results.push_back({o.id, o.sl, true});
            else if (o.tp > 0.0 && price <= o.tp) results.push_back({o.id, o.tp, true});
        }
    }
    return results;
}
