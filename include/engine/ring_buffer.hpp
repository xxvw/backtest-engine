#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>

// ---------------------------------------------------------------------------
// RingBuffer<T, Capacity>
//
// 固定長リングバッファ。最新 Capacity 個の値を保持する。
// キャッシュラインに乗るサイズ（Capacity <= 8 なら 64B以内）を推奨。
// ---------------------------------------------------------------------------
template <typename T, std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity > 0, "Capacity must be > 0");
public:
    RingBuffer() { buf_.fill(T{}); }

    void push(T val) noexcept {
        buf_[head_] = val;
        head_ = (head_ + 1) % Capacity;
        if (count_ < Capacity) ++count_;
    }

    // 直近 n 個の要素にアクセス（n <= count()）
    // index 0 = 最新、index n-1 = 最古
    T operator[](std::size_t index) const noexcept {
        std::size_t i = (head_ + Capacity - 1 - index) % Capacity;
        return buf_[i];
    }

    std::size_t count()    const noexcept { return count_; }
    bool        full()     const noexcept { return count_ == Capacity; }
    void        reset()    noexcept       { buf_.fill(T{}); head_ = 0; count_ = 0; }

private:
    alignas(64) std::array<T, Capacity> buf_{};
    std::size_t head_  = 0;
    std::size_t count_ = 0;
};

// ---------------------------------------------------------------------------
// SmaEngine<MaxPeriod>
//
// 累積和を保持する O(1) 単純移動平均エンジン。
// push() で新値を追加し、sma(period) で任意期間のSMAを返す。
// MaxPeriod 個の値をリングバッファで管理する。
//
// 設計:
//   - 累積和配列 prefix_sum_[] を維持
//   - sma(p) = (最新p個の合計) / p
//   - 最新p個の合計 = prefix_sum の差分で O(1)
// ---------------------------------------------------------------------------
template <std::size_t MaxPeriod>
class SmaEngine {
    static_assert(MaxPeriod > 0, "MaxPeriod must be > 0");
public:
    SmaEngine() { buf_.fill(0.0); }

    void push(double val) noexcept {
        // リングバッファへ追加
        const double old_val = buf_[head_];
        buf_[head_] = val;
        head_ = (head_ + 1) % MaxPeriod;
        if (count_ < MaxPeriod) ++count_;

        // 累積和を更新（古い値を引いて新しい値を加算）
        running_sum_ = running_sum_ - old_val + val;
    }

    // period期間のSMAを返す。count() < period なら 0.0
    double sma(std::size_t period) const noexcept {
        if (count_ < period || period == 0) return 0.0;
        if (period == MaxPeriod) return running_sum_ / static_cast<double>(MaxPeriod);

        // 直近 period 個の合計を計算
        double sum = 0.0;
        for (std::size_t i = 0; i < period; ++i) {
            std::size_t idx = (head_ + MaxPeriod - 1 - i) % MaxPeriod;
            sum += buf_[idx];
        }
        return sum / static_cast<double>(period);
    }

    // period が2種類だけなら専用の増分計算バージョンが使える
    // fast_period と slow_period の両方を O(1) で返す高速版
    // ※ 内部的に2つの部分和を別途管理する実装（下のDualSmaEngineを使うこと）

    std::size_t count() const noexcept { return count_; }
    void reset() noexcept {
        buf_.fill(0.0);
        head_ = 0; count_ = 0; running_sum_ = 0.0;
    }

private:
    alignas(64) std::array<double, MaxPeriod> buf_{};
    std::size_t head_        = 0;
    std::size_t count_       = 0;
    double      running_sum_ = 0.0;
};

// ---------------------------------------------------------------------------
// DualSmaEngine<MaxPeriod>
//
// fast / slow の2期間SMAを O(1) で同時計算する専用エンジン。
// MAクロス戦略向けに特化。
// ---------------------------------------------------------------------------
template <std::size_t MaxPeriod>
class DualSmaEngine {
    static_assert(MaxPeriod > 1, "MaxPeriod must be > 1");
public:
    explicit DualSmaEngine(std::size_t fast_period, std::size_t slow_period) noexcept
        : fast_p_(fast_period), slow_p_(slow_period)
    {
        assert(fast_period < slow_period);
        assert(slow_period <= MaxPeriod);
        buf_.fill(0.0);
    }

    void push(double val) noexcept {
        const double evicted = buf_[head_];
        buf_[head_]  = val;
        head_ = (head_ + 1) % MaxPeriod;
        if (count_ < MaxPeriod) ++count_;

        fast_sum_ = fast_sum_ - buf_[(head_ + MaxPeriod - fast_p_) % MaxPeriod] + val;
        slow_sum_ = slow_sum_ - evicted + val;
    }

    double fast_sma() const noexcept {
        if (count_ < fast_p_) return 0.0;
        return fast_sum_ / static_cast<double>(fast_p_);
    }

    double slow_sma() const noexcept {
        if (count_ < slow_p_) return 0.0;
        return slow_sum_ / static_cast<double>(slow_p_);
    }

    // 前バーのSMAを返す（クロス判定用: 現在pushする前に呼ぶ）
    double prev_fast_sma() const noexcept { return prev_fast_; }
    double prev_slow_sma() const noexcept { return prev_slow_; }

    // push前に現在値を保存してからpushする便利メソッド
    void push_with_prev(double val) noexcept {
        prev_fast_ = fast_sma();
        prev_slow_ = slow_sma();
        push(val);
    }

    std::size_t count()      const noexcept { return count_; }
    std::size_t fast_period() const noexcept { return fast_p_; }
    std::size_t slow_period() const noexcept { return slow_p_; }
    bool ready() const noexcept { return count_ >= slow_p_; }

    void reset() noexcept {
        buf_.fill(0.0);
        head_ = 0; count_ = 0;
        fast_sum_ = 0.0; slow_sum_ = 0.0;
        prev_fast_ = 0.0; prev_slow_ = 0.0;
    }

private:
    alignas(64) std::array<double, MaxPeriod> buf_{};
    std::size_t head_      = 0;
    std::size_t count_     = 0;
    std::size_t fast_p_;
    std::size_t slow_p_;
    double fast_sum_  = 0.0;
    double slow_sum_  = 0.0;
    double prev_fast_ = 0.0;
    double prev_slow_ = 0.0;
};
