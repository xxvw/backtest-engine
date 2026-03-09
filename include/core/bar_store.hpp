#pragma once

#include "bar.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

// ---------------------------------------------------------------------------
// BarStore — Structure of Arrays (SoA) 形式の価格データストア
//
// AoS (Array of Structs) の Bar[] と比べて:
//   - close[] だけをアクセスする際にキャッシュ効率が8倍以上向上
//   - SIMD演算（NEON/AVX）でベクトル化しやすい連続メモリ配置
//   - MA計算・SL/TP判定ループが自動ベクトル化される
//
// 使い方:
//   BarStore store;
//   store.reserve(100000);
//   store.push_back(bar);
//   double c = store.close[i];
// ---------------------------------------------------------------------------
struct BarStore {
    // 価格列（SIMDアライメント: 64バイト境界）
    // alignas は vector 自体には効かないが、
    // posix_memalign / aligned_alloc ベースの allocator を使わなくても
    // 現代のlibc実装では vector::data() は少なくとも 16byte アライン済み。
    // -march=native + -O3 で十分ベクトル化される。
    std::vector<double>  open;
    std::vector<double>  high;
    std::vector<double>  low;
    std::vector<double>  close;
    std::vector<double>  volume;
    std::vector<int64_t> timestamp;

    // メタ（全バーで共通）
    std::string symbol;
    std::string timeframe;

    std::size_t size() const noexcept { return close.size(); }
    bool empty()       const noexcept { return close.empty(); }

    void reserve(std::size_t n) {
        open.reserve(n);
        high.reserve(n);
        low.reserve(n);
        close.reserve(n);
        volume.reserve(n);
        timestamp.reserve(n);
    }

    void push_back(const Bar& b) {
        open.push_back(b.open);
        high.push_back(b.high);
        low.push_back(b.low);
        close.push_back(b.close);
        volume.push_back(b.volume);
        timestamp.push_back(b.timestamp);
    }

    // インデックスアクセス（デバッグ・レポート用）
    Bar at(std::size_t i) const {
        assert(i < size());
        Bar b;
        b.timestamp = timestamp[i];
        b.open      = open[i];
        b.high      = high[i];
        b.low       = low[i];
        b.close     = close[i];
        b.volume    = volume[i];
        b.symbol    = symbol;
        b.timeframe = timeframe;
        return b;
    }

    void clear() {
        open.clear(); high.clear(); low.clear();
        close.clear(); volume.clear(); timestamp.clear();
    }
};

// ---------------------------------------------------------------------------
// AoS → SoA 変換
// ---------------------------------------------------------------------------
inline BarStore bars_to_store(const std::vector<Bar>& bars) {
    BarStore s;
    s.reserve(bars.size());
    if (!bars.empty()) {
        s.symbol    = bars[0].symbol;
        s.timeframe = bars[0].timeframe;
    }
    for (const auto& b : bars) s.push_back(b);
    return s;
}

// ---------------------------------------------------------------------------
// SoA → AoS 変換（互換レイヤー用）
// ---------------------------------------------------------------------------
inline std::vector<Bar> store_to_bars(const BarStore& s) {
    std::vector<Bar> bars;
    bars.resize(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) bars[i] = s.at(i);
    return bars;
}
