#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "generation/models/room/geometry.hpp"
#include "generation/models/room/prefab.hpp"
#include "generation/models/room/transform.hpp"

namespace rw {
    struct RoomVariant {
        // Index in VariantTable, unique across variants of all prefabs.
        uint32_t id = 0;

        RoomPrefab::Id prefab_id;

        // First transform in the iteration order that produced this geometry.
        RoomTransform transform;

        // Geometry after applying the transform, normalized to (0, 0).
        RoomGeometry geometry;

        static std::vector<RoomVariant> build_from_prefab(const RoomPrefab& prefab);
    };

    // All variants of all prefabs. Built once; variant addresses remain stable.
    class VariantTable {
    public:
        explicit VariantTable(std::span<const RoomPrefab> prefabs);

        VariantTable(const VariantTable&) = delete;
        VariantTable& operator=(const VariantTable&) = delete;
        VariantTable(VariantTable&&) = default;
        VariantTable& operator=(VariantTable&&) = default;

        // Variants of the prefab at the given index in the prefab list.
        [[nodiscard]] std::span<const RoomVariant> of_prefab(size_t prefab_index) const;

    private:
        std::vector<RoomVariant> variants_;
        std::vector<std::pair<uint32_t, uint32_t>> ranges_;
    };

    // Geometry key: canonical outline and sorted socket segments (IDs are excluded).
    std::vector<int> geometry_key(const RoomGeometry& geometry);
}
