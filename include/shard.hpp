#pragma once

#include <unordered_map>
#include <mutex>
#include <random>
#include <cstdint>
#include <iterator>
#include <atomic>

template<typename K, typename V>
struct Shard {
    std::unordered_map<K, V> cache;
    std::unordered_map<K, uint32_t> timestamps;

    std::atomic<uint32_t> counter{0};
    std::mutex mtx;

    void evict_one() {
        if (cache.empty()) return;

        if (cache.size() == 1) {
            auto it = cache.begin();
            timestamps.erase(it->first);
            cache.erase(it);
            return;
        }

        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<size_t> dist(0, cache.size() - 1);

        // 2-random policy
        auto it1 = std::next(cache.begin(), dist(rng));
        auto it2 = std::next(cache.begin(), dist(rng));

        // Evict older (smaller timestamp)
        auto to_remove = (timestamps[it1->first] < timestamps[it2->first]) ? it1 : it2;

        timestamps.erase(to_remove->first);
        cache.erase(to_remove);
    }
};
