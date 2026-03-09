#include <gtest/gtest.h>
#include "engine/thread_pool.hpp"
#include <atomic>
#include <chrono>
#include <vector>

TEST(ThreadPoolTest, BasicSubmitAndGet) {
    ThreadPool pool(2);
    auto fut = pool.submit([] { return 42; });
    EXPECT_EQ(fut.get(), 42);
}

TEST(ThreadPoolTest, MultipleTasksParallel) {
    ThreadPool pool(4);
    std::atomic<int> counter{0};
    const int N = 100;

    std::vector<std::future<void>> futures;
    for (int i = 0; i < N; ++i) {
        futures.push_back(pool.submit([&counter] {
            ++counter;
        }));
    }
    for (auto& f : futures) f.get();

    EXPECT_EQ(counter.load(), N);
}

TEST(ThreadPoolTest, WaitAll) {
    ThreadPool pool(2);
    std::atomic<int> done{0};
    const int N = 10;

    for (int i = 0; i < N; ++i) {
        pool.submit([&done] {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ++done;
        });
    }
    pool.wait_all();
    EXPECT_EQ(done.load(), N);
}

TEST(ThreadPoolTest, ReturnValue) {
    ThreadPool pool(2);
    auto fut1 = pool.submit([] { return 10; });
    auto fut2 = pool.submit([] { return 20; });
    EXPECT_EQ(fut1.get() + fut2.get(), 30);
}

TEST(ThreadPoolTest, ExceptionPropagation) {
    ThreadPool pool(1);
    auto fut = pool.submit([]() -> int {
        throw std::runtime_error("test error");
        return 0;
    });
    EXPECT_THROW(fut.get(), std::runtime_error);
}
