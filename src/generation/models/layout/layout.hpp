#pragma once

#include <vector>

#include "generation/models/layout/placed_connection.hpp"
#include "generation/models/layout/placed_room.hpp"

namespace rw {
    struct Layout {
        std::vector<PlacedRoom> rooms;
        std::vector<PlacedConnection> connections;
    };
}
