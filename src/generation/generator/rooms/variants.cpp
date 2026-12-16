#include "variants.hpp"

#include <algorithm>
#include <array>
#include <set>

#include <glm/common.hpp>

namespace rw {
    std::vector<int> geometry_key(const RoomGeometry& geometry) {
        const auto outline = geometry.outline();

        std::vector<int> key;
        key.reserve(1 + outline.size() * 2 + geometry.sockets().size() * 4);

        // The outline length separates the outline from the line segments.
        key.push_back(static_cast<int>(outline.size()));
        for (const auto& p : outline) {
            key.push_back(p.x);
            key.push_back(p.y);
        }

        // Sockets are axis-aligned, so component-wise min and max give the segment endpoints in a consistent order.
        std::vector<std::array<int, 4>> segments;
        segments.reserve(geometry.sockets().size());
        for (const auto& socket : geometry.sockets()) {
            const auto lo = glm::min(socket.start, socket.end);
            const auto hi = glm::max(socket.start, socket.end);
            segments.push_back({lo.x, lo.y, hi.x, hi.y});
        }
        std::ranges::sort(segments);

        for (const auto& segment : segments) {
            key.insert(key.end(), segment.begin(), segment.end());
        }

        return key;
    }

    std::vector<RoomVariant> RoomVariant::build_from_prefab(const RoomPrefab& prefab) {
        std::vector<RoomVariant> variants;
        std::set<std::vector<int>> seen;

        for_each_supported_transform(prefab.support_transformations, [&](RoomTransform transform) {
            auto geometry = prefab.geometry.transform_room_geometry(transform);
            if (seen.insert(geometry_key(geometry)).second) {
                variants.push_back(RoomVariant{
                    .prefab_id = prefab.id,
                    .transform = transform,
                    .geometry = std::move(geometry),
                });
            }
        });

        return variants;
    }

    VariantTable::VariantTable(std::span<const RoomPrefab> prefabs) {
        ranges_.reserve(prefabs.size());

        for (const auto& prefab : prefabs) {
            const auto begin = static_cast<uint32_t>(variants_.size());

            for (auto& variant : RoomVariant::build_from_prefab(prefab)) {
                variant.id = static_cast<uint32_t>(variants_.size());
                variants_.push_back(std::move(variant));
            }

            ranges_.emplace_back(begin, static_cast<uint32_t>(variants_.size()));
        }
    }

    std::span<const RoomVariant> VariantTable::of_prefab(size_t prefab_index) const {
        const auto [begin, end] = ranges_[prefab_index];
        return std::span(variants_).subspan(begin, end - begin);
    }
}
