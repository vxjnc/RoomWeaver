#include "config_space.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_map>

#include <UTL/assertion.hpp>
#include <glm/common.hpp>

#include "generation/generator/geometry/geometry_ops.hpp"

namespace rw {
    namespace {
        using Point = RoomGeometry::Point;

        // A socket represented as a range along a side: along = axis along the side (0 = x, 1 = y).
        struct SocketSpan {
            int along;
            int fixed;
            int lo;
            int hi;
        };

        SocketSpan socket_span(const SocketPrefab& socket) {
            const int along = socket.start.y == socket.end.y ? 0 : 1;
            const int a = socket.start[along];
            const int b = socket.end[along];

            return {along, socket.start[1 - along], std::min(a, b), std::max(a, b)};
        }

        Segment make_segment(const SocketSpan& span, int start, int end) {
            if (span.along == 0) {
                return {{start, span.fixed}, {end, span.fixed}};
            }

            return {{span.fixed, start}, {span.fixed, end}};
        }

        // Touching is allowed; only overlapping interiors are forbidden.
        bool overlaps(const RoomGeometry& a, const Rect2i& bounds_a, const RoomGeometry& b, const Rect2i& bounds_b,
                      glm::ivec2 shift) {
            if (!bounds_a.intersects(Rect2i{bounds_b.position + shift, bounds_b.size})) {
                return false;
            }

            return overlap_area(a, b, shift) > 0;
        }
    }

    int socket_length(const SocketPrefab& socket) {
        return std::abs(socket.end.x - socket.start.x) + std::abs(socket.end.y - socket.start.y);
    }

    bool rooms_overlap(const RoomGeometry& a, const RoomGeometry& b, glm::ivec2 shift) {
        return overlaps(a, Rect2i::bounding(a.outline()), b, Rect2i::bounding(b.outline()), shift);
    }

    std::vector<DoorWindow> door_windows(const RoomGeometry& a, const RoomGeometry& b, const SocketLink& link,
                                         glm::ivec2 shift, int width) {
        const SocketSpan span_a = socket_span(a.sockets()[link.socket_a]);
        const SocketSpan span_b = socket_span(b.sockets()[link.socket_b]);

        const int slide = shift[span_a.along];
        const int first = std::max(span_a.lo, span_b.lo + slide);
        const int last = std::min(span_a.hi, span_b.hi + slide) - width;

        std::vector<DoorWindow> windows;
        for (int start = first; start <= last; ++start) {
            windows.push_back({
                make_segment(span_a, start, start + width),
                make_segment(span_b, start - slide, start - slide + width),
            });
        }

        return windows;
    }

    ConfigSpaceBuilder::ConfigSpaceBuilder(int min_corridor_length, int max_corridor_length, int corridor_width)
        : min_corridor_length_(min_corridor_length), max_corridor_length_(max_corridor_length),
          corridor_width_(corridor_width) {
        ASSERT(min_corridor_length >= 0, "Minimum corridor length must be non-negative");
        ASSERT(min_corridor_length <= max_corridor_length,
               "Minimum corridor length must not exceed maximum corridor length");
        ASSERT(corridor_width >= 1, "Corridor width must be at least 1");
    }

    const ConfigSpace& ConfigSpaceBuilder::pair(const RoomVariant& a, const RoomVariant& b) {
        const uint64_t key = (uint64_t{a.id} << 32) | b.id;

        if (const auto it = cache_.find(key); it != cache_.end()) {
            return it->second;
        }

        return cache_.emplace(key, build(a.geometry, b.geometry)).first->second;
    }

    ConfigSpace ConfigSpaceBuilder::raw_links(const RoomGeometry& a, const RoomGeometry& b) const {
        const auto sockets_a = a.sockets();
        const auto sockets_b = b.sockets();
        const auto normals_a = a.socket_normals();
        const auto normals_b = b.socket_normals();

        ConfigSpace links;

        for (size_t i = 0; i < sockets_a.size(); ++i) {
            const SocketSpan span_a = socket_span(sockets_a[i]);

            if (span_a.hi - span_a.lo < corridor_width_) {
                continue;
            }

            for (size_t j = 0; j < sockets_b.size(); ++j) {
                // Sockets must face each other.
                if (normals_b[j] != -normals_a[i]) {
                    continue;
                }

                const SocketSpan span_b = socket_span(sockets_b[j]);

                if (span_b.hi - span_b.lo < corridor_width_) {
                    continue;
                }

                for (int length = min_corridor_length_; length <= max_corridor_length_; ++length) {
                    // Sockets must face each other.
                    const int across = span_a.fixed + normals_a[i][1 - span_a.along] * length - span_b.fixed;

                    // B slides along its side while the window of width `width` fits within both sockets.
                    const int slide_min = span_a.lo + corridor_width_ - span_b.hi;
                    const int slide_max = span_a.hi - corridor_width_ - span_b.lo;

                    for (int slide = slide_min; slide <= slide_max; ++slide) {
                        const glm::ivec2 shift =
                            span_a.along == 0 ? glm::ivec2{slide, across} : glm::ivec2{across, slide};

                        links[shift].push_back(SocketLink{
                            .socket_a = static_cast<uint16_t>(i),
                            .socket_b = static_cast<uint16_t>(j),
                            .corridor_length = length,
                        });
                    }
                }
            }
        }

        return links;
    }

    ConfigSpace ConfigSpaceBuilder::build(const RoomGeometry& a, const RoomGeometry& b) const {
        ConfigSpace links = raw_links(a, b);

        const Rect2i bounds_a = Rect2i::bounding(a.outline());
        const Rect2i bounds_b = Rect2i::bounding(b.outline());

        std::erase_if(links, [&](const auto& entry) { return overlaps(a, bounds_a, b, bounds_b, entry.first); });

        return links;
    }

    std::vector<Candidate> sampling_order(std::vector<Candidate> candidates, RandomStream& rng) {
        return grouped_shuffle(std::move(candidates), [](const Candidate& c) { return c.group; }, rng);
    }

    const Candidate& pick_candidate(std::span<const Candidate> candidates, RandomStream& rng) {
        ASSERT(!candidates.empty(), "No candidates to pick from");

        std::vector<uint32_t> groups;
        groups.reserve(candidates.size());
        for (const Candidate& candidate : candidates) {
            groups.push_back(candidate.group);
        }
        std::ranges::sort(groups);
        groups.erase(std::ranges::unique(groups).begin(), groups.end());

        const uint32_t group = groups[rng.index(groups)];

        std::vector<const Candidate*> members;
        for (const Candidate& candidate : candidates) {
            if (candidate.group == group) {
                members.push_back(&candidate);
            }
        }

        return *members[rng.index(members)];
    }

    std::vector<Candidate> candidate_positions(ConfigSpaceBuilder& builder, const RoomVariant& new_variant,
                                               std::span<const PlacedVariant> neighbors) {
        ASSERT(!neighbors.empty(), "At least one placed neighbor is required");

        struct Satisfied {
            uint16_t neighbor;
            const std::vector<SocketLink>* links;
        };

        // World position of the new room -> which neighbors are connected and how.
        std::unordered_map<glm::ivec2, std::vector<Satisfied>> satisfied;

        for (size_t i = 0; i < neighbors.size(); ++i) {
            const ConfigSpace& space = builder.pair(neighbors[i].variant, new_variant);

            for (const auto& [shift, links] : space) {
                satisfied[neighbors[i].position + shift].push_back({static_cast<uint16_t>(i), &links});
            }
        }

        size_t best = 0;
        for (const auto& [position, entries] : satisfied) {
            best = std::max(best, entries.size());
        }

        std::vector<glm::ivec2> positions;
        for (const auto& [position, entries] : satisfied) {
            if (entries.size() == best) {
                positions.push_back(position);
            }
        }
        std::ranges::sort(positions,
                          [](const glm::ivec2& a, const glm::ivec2& b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });

        std::map<std::vector<int>, uint32_t> group_ids;
        std::vector<Candidate> candidates;
        candidates.reserve(positions.size());

        for (const glm::ivec2& position : positions) {
            const auto& entries = satisfied.at(position);

            Candidate candidate{.position = position, .satisfied = {}, .group = 0};
            candidate.satisfied.reserve(entries.size());

            std::vector<int> key;

            for (const Satisfied& entry : entries) {
                candidate.satisfied.push_back(entry.neighbor);

                key.push_back(entry.neighbor);
                key.push_back(static_cast<int>(entry.links->size()));
                for (const SocketLink& link : *entry.links) {
                    key.push_back(link.socket_a);
                    key.push_back(link.socket_b);
                    key.push_back(link.corridor_length);
                }
            }

            candidate.group =
                group_ids.try_emplace(std::move(key), static_cast<uint32_t>(group_ids.size())).first->second;
            candidates.push_back(std::move(candidate));
        }

        return candidates;
    }
}
