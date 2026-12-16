#pragma once

#include <UTL/strong_type.hpp>

#include "generation/models/room/geometry.hpp"
#include "generation/models/room/room_role.hpp"
#include "generation/models/room/transform.hpp"

namespace rw {
    struct RoomPrefab {
        using Id = utl::strong_type::Arithmetic<uint32_t, class RoomPrefabIdTag>;

        Id id;
        rw::RoomRole role;
        RoomGeometry geometry;

        RoomTransform support_transformations = ALL_TRANSFORMS;
    };
}
