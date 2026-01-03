#pragma once

#include "shard.hpp"

#include <array>
#include <optional>
#include <functional>
#include <stdexcept>


template<typename K, typename V, size_t SHARD_COUNT = 64>
class LRU {
    private:
        std::array<Shard<K, V>, SHARD_COUNT> shards;
        size_t capacity_per_shard;

        size_t shard_index(const K& key) const {
            return std::hash<K>{}(key) % SHARD_COUNT;
        }

    public:
        explicit LRU(size_t total_capacity) : 
                    capacity_per_shard(total_capacity / SHARD_COUNT ? 
                    total_capacity / SHARD_COUNT : 1)
        {}

        void insert(const K& key, const V& value) {
            auto& shard = shards[shard_index(key)];
            std::lock_guard<std::mutex> lock(shard.mtx);

            shard.cache[key] = value;
            uint32_t ts = shard.counter.fetch_add(1, std::memory_order_relaxed) + 1;
            shard.timestamps[key] = ts;

            if (shard.cache.size() > capacity_per_shard) {
                shard.evict_one();
            }
        }

        std::optional<V> get(const K& key) {
            auto& shard = shards[shard_index(key)];
            std::lock_guard<std::mutex> lock(shard.mtx);

            auto it = shard.cache.find(key);
            if (it == shard.cache.end()) {
                return std::nullopt;
            }

            uint32_t ts =
                shard.counter.fetch_add(1, std::memory_order_relaxed) + 1;
            shard.timestamps[key] = ts;
            
            return it->second;
        }

        bool erase(const K& key) {
            auto& shard = shards[shard_index(key)];
            std::lock_guard<std::mutex> lock(shard.mtx);

            auto it = shard.cache.find(key);
            if (it == shard.cache.end()) return false;

            shard.timestamps.erase(key);
            shard.cache.erase(it);
            return true;
        }

        size_t size() const {
            size_t total = 0;
            for (auto& shard : shards) {
                std::lock_guard<std::mutex> lock(shard.mtx);
                total += shard.cache.size();
            }
            return total;
        }
};
