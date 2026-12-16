#include "placed_room.hpp"

#include <algorithm>
#include <format>
#include <utility>

#include <UTL/assertion.hpp>

namespace rw {
    PlacedRoom::PlacedRoom(FlowNode::Id node_id, RoomPrefab::Id prefab_id, glm::ivec2 position, RoomTransform transform,
                           RoomGeometry geometry)
        : node_id{node_id}, prefab_id{prefab_id}, transform(transform), geometry(std::move(geometry)),
          position_(position) {
        world_outline_.reserve(this->geometry.outline().size());
        for (const auto& point : this->geometry.outline()) {
            world_outline_.push_back(point + position_);
        }
    }

    std::pair<glm::ivec2, glm::ivec2> PlacedRoom::socket_segment(SocketPrefab::Id socket_id) const {
        const auto sockets = geometry.sockets();
        const auto it = std::ranges::find(sockets, socket_id, &SocketPrefab::id);

        ASSERT(static_cast<bool>(it != sockets.end()),
               std::format("Room '{}' has no socket '{}'", node_id.get(), socket_id.get()).c_str());

        return {position_ + it->start, position_ + it->end};
    }
}
