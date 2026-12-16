#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glm/gtx/hash.hpp>
#include <glm/vec2.hpp>

#include "generation/generator/rooms/variants.hpp"
#include "generation/models/room/geometry.hpp"
#include "generation/models/room/socket_prefab.hpp"
#include "generation/models/room/transform.hpp"
#include "random/rng.hpp"

namespace rw {
    using Segment = std::pair<glm::ivec2, glm::ivec2>;

    struct SocketLink {
        // Indices in geometry.sockets() for rooms A and B.
        uint16_t socket_a, socket_b;
        int corridor_length;

        bool operator==(const SocketLink&) const = default;
    };

    // Offset position(B) - position(A) -> ways to connect the rooms at this offset.
    using ConfigSpace = std::unordered_map<glm::ivec2, std::vector<SocketLink>>;

    // Door opening in the local coordinates of each room.
    struct DoorWindow {
        Segment door_a;
        Segment door_b;
    };

    [[nodiscard]] int socket_length(const SocketPrefab& socket);

    // Whether the room interiors overlap (touching is allowed). shift = position(B) - position(A).
    [[nodiscard]] bool rooms_overlap(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift);

    // All door openings of width `width` that fit within both sockets at the given offset of B.
    [[nodiscard]] std::vector<DoorWindow> door_windows(const RoomGeometry& a, const RoomGeometry& b,
                                                       const SocketLink& link, glm::ivec2 shift, int width);

    class ConfigSpaceBuilder {
    public:
        ConfigSpaceBuilder(int min_corridor_length, int max_corridor_length, int corridor_width);

        [[nodiscard]] int min_corridor_length() const noexcept { return min_corridor_length_; }
        [[nodiscard]] int max_corridor_length() const noexcept { return max_corridor_length_; }
        [[nodiscard]] int corridor_width() const noexcept { return corridor_width_; }

        // Valid offsets for a pair of variants (the result is cached, the reference remains valid).
        [[nodiscard]] const ConfigSpace& pair(const RoomVariant& a, const RoomVariant& b);

        // All socket connections without checking for room overlaps.
        [[nodiscard]] ConfigSpace raw_links(const RoomGeometry& a, const RoomGeometry& b) const;

    private:
        [[nodiscard]] ConfigSpace build(const RoomGeometry& a, const RoomGeometry& b) const;

        int min_corridor_length_;
        int max_corridor_length_;
        int corridor_width_;

        // Key: (variant A ID << 32) | variant B ID.
        std::unordered_map<uint64_t, ConfigSpace> cache_;
    };

    struct PlacedVariant {
        const RoomVariant& variant;
        glm::ivec2 position;
    };

    struct Candidate {
        glm::ivec2 position;

        // Indices of neighbors (in the input list) whose connections are satisfied at this position.
        std::vector<uint16_t> satisfied;

        // Group ID: positions with the same set of satisfied connections (sockets and length) form a group from which
        // one is selected during random iteration.
        uint32_t group;
    };

    // Iteration order: a random group first, then a random item within it, without repetition.
    template <typename T, typename KeyOf>
    [[nodiscard]] std::vector<T> grouped_shuffle(std::vector<T> items, KeyOf key_of, RandomStream& rng) {
        using Key = std::invoke_result_t<KeyOf, const T&>;

        std::unordered_map<Key, size_t> pool_of;
        std::vector<std::vector<T>> pools;

        const size_t total = items.size();
        for (T& item : items) {
            const auto [it, inserted] = pool_of.try_emplace(key_of(item), pools.size());
            if (inserted) {
                pools.emplace_back();
            }
            pools[it->second].push_back(std::move(item));
        }

        for (auto& pool : pools) {
            rng.shuffle(pool);
        }

        std::vector<T> order;
        order.reserve(total);

        while (!pools.empty()) {
            const size_t index = rng.index(pools);

            order.push_back(std::move(pools[index].back()));
            pools[index].pop_back();

            if (pools[index].empty()) {
                if (index + 1 != pools.size()) {
                    pools[index] = std::move(pools.back());
                }
                pools.pop_back();
            }
        }

        return order;
    }

    [[nodiscard]] std::vector<Candidate> sampling_order(std::vector<Candidate> candidates, RandomStream& rng);

    // One random group, then one random candidate within it (candidates is not empty).
    [[nodiscard]] const Candidate& pick_candidate(std::span<const Candidate> candidates, RandomStream& rng);

    // Positions of the new room that satisfy the maximum number of connections with neighbors (sorted by x, then y).
    [[nodiscard]] std::vector<Candidate> candidate_positions(ConfigSpaceBuilder& builder,
                                                             const RoomVariant& new_variant,
                                                             std::span<const PlacedVariant> neighbors);
}
