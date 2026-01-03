#include "lru.hpp"
#include <iostream>

#include <chrono>
#include <random>
#include <thread>
#include <vector>
#include <atomic>
#include <algorithm>
#include <numeric>

using namespace std;
using namespace std::chrono;

constexpr size_t CACHE_CAPACITY = 1'000'000;
constexpr size_t NUM_KEYS       = 2'000'000;
constexpr size_t NUM_THREADS    = 8;
constexpr size_t OPS_PER_THREAD = 500'000;


void test(){
    LRU<int, std::string, 32> cache(100);

    cache.insert(1, "one");
    cache.insert(2, "two");
    cache.insert(3, "three");
    cache.insert(4, "four");
    cache.insert(5, "five");

    if (auto v = cache.get(1)) {
        std::cout << *v << "\n";
    }
}

void benchmark(){
    using Cache = LRU<uint64_t, uint64_t, 64>;
    Cache cache(CACHE_CAPACITY);

    cout << "Preloading cache...\n";

    for (uint64_t i = 0; i < CACHE_CAPACITY; ++i) {
        cache.insert(i, i * 10);
    }

    atomic<uint64_t> hits{0};
    atomic<uint64_t> misses{0};

    vector<vector<uint64_t>> latencies(NUM_THREADS);

    auto worker = [&](int tid) {
        std::mt19937_64 rng(tid + 123);
        std::uniform_int_distribution<uint64_t> key_dist(0, NUM_KEYS - 1);
        std::uniform_int_distribution<int> op_dist(0, 99); // 80% get, 20% insert

        latencies[tid].reserve(OPS_PER_THREAD);

        for (size_t i = 0; i < OPS_PER_THREAD; ++i) {
            uint64_t key = key_dist(rng);
            int op = op_dist(rng);

            auto start = steady_clock::now();

            if (op < 80) {
                auto v = cache.get(key);
                if (v) hits++;
                else misses++;
            } else {
                cache.insert(key, key * 10);
            }

            auto end = steady_clock::now();
            latencies[tid].push_back(
                duration_cast<nanoseconds>(end - start).count()
            );
        }
    };

    cout << "Running benchmark...\n";
    auto bench_start = steady_clock::now();

    vector<thread> threads;
    for (int i = 0; i < NUM_THREADS; ++i) {
        threads.emplace_back(worker, i);
    }

    for (auto& t : threads) t.join();

    auto bench_end = steady_clock::now();

    // Merge latencies
    vector<uint64_t> all_latencies;
    for (auto& v : latencies) {
        all_latencies.insert(all_latencies.end(), v.begin(), v.end());
    }

    sort(all_latencies.begin(), all_latencies.end());

    auto pct = [&](double p) {
        return all_latencies[
            static_cast<size_t>(p * all_latencies.size())
        ];
    };

    uint64_t total_ops = NUM_THREADS * OPS_PER_THREAD;
    double seconds =
        duration_cast<duration<double>>(bench_end - bench_start).count();

    cout << "\n---- Results ----\n";
    cout << "Threads           : " << NUM_THREADS << "\n";
    cout << "Total ops         : " << total_ops << "\n";
    cout << "Duration (s)      : " << seconds << "\n";
    cout << "Throughput (ops/s): " << (total_ops / seconds) << "\n";
    cout << "Hit rate          : "
         << (100.0 * hits / (hits + misses)) << "%\n";

    cout << "\nLatency (nanoseconds)\n";
    cout << "p50 : " << pct(0.50) << "\n";
    cout << "p95 : " << pct(0.95) << "\n";
    cout << "p99 : " << pct(0.99) << "\n";
    cout << "max : " << all_latencies.back() << "\n";
}

int main() {
    benchmark();

    return 0;
}
