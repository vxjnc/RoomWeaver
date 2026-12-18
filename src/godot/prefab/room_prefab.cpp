#include "room_prefab.hpp"

#include <algorithm>
#include <set>
#include <utility>
#include <vector>

#include <glm/vec2.hpp>
#include <magic_enum/magic_enum.hpp>

#include "godot/utils/enum_utils.hpp"
#include "godot/utils/grid.hpp"

using namespace godot;

namespace {
    bool is_valid_role(rw::RoomRole role) { return role != rw::RoomRole::Count && magic_enum::enum_contains(role); }

    bool point_on_segment(glm::ivec2 r, glm::ivec2 p, glm::ivec2 q) {
        const int64_t cross = int64_t{q.x - p.x} * (r.y - p.y) - int64_t{q.y - p.y} * (r.x - p.x);
        return cross == 0 && r.x >= std::min(p.x, q.x) && r.x <= std::max(p.x, q.x) && r.y >= std::min(p.y, q.y) &&
               r.y <= std::max(p.y, q.y);
    }

    // Both ends of the segment lie on the same edge of the outline.
    bool segment_on_outline(const std::vector<glm::ivec2>& outline, glm::ivec2 a, glm::ivec2 b) {
        for (size_t i = 0; i < outline.size(); ++i) {
            const glm::ivec2 p = outline[i];
            const glm::ivec2 q = outline[(i + 1) % outline.size()];
            if (point_on_segment(a, p, q) && point_on_segment(b, p, q)) {
                return true;
            }
        }
        return false;
    }
}

std::optional<rw::RoomPrefab> RWRoomPrefab::to_core(double cell_size) const {
    ERR_FAIL_COND_V_MSG(cell_size <= 0.0, std::nullopt,
                        vformat("RWRoomPrefab %d: cell_size must be greater than zero.", id_));
    ERR_FAIL_COND_V_MSG(id_ < 0 || id_ > rw::gd::MAX_CORE_ID, std::nullopt,
                        vformat("RWRoomPrefab: id %d is out of range [0, %d].", id_, rw::gd::MAX_CORE_ID));
    ERR_FAIL_COND_V_MSG(!is_valid_role(role_), std::nullopt, vformat("RWRoomPrefab %d: invalid room role.", id_));

    const auto transform_bits = std::to_underlying(support_transformations_);
    ERR_FAIL_COND_V_MSG((transform_bits & ~std::to_underlying(rw::ALL_TRANSFORMS)) != 0, std::nullopt,
                        vformat("RWRoomPrefab %d: support_transformations contains unknown flags.", id_));
    ERR_FAIL_COND_V_MSG((transform_bits & std::to_underlying(rw::ROTATIONS_MASK)) == 0, std::nullopt,
                        vformat("RWRoomPrefab %d: support_transformations must contain at least one rotation.", id_));

    // Points are rounded to the nearest cell; a point that is not on the grid is reported.
    const auto to_grid = [&](Vector2 point, const String& what) {
        if (!rw::gd::on_grid(point, cell_size)) {
            WARN_PRINT(vformat("RWRoomPrefab %d: %s (%s, %s) is off the grid (cell size %s) and was rounded.", id_,
                               what, point.x, point.y, cell_size));
        }
        return rw::gd::to_cell(point, cell_size);
    };

    const int64_t point_count = outline_.size();
    ERR_FAIL_COND_V_MSG(point_count < 3, std::nullopt,
                        vformat("RWRoomPrefab %d: outline needs at least 3 points, got %d.", id_, point_count));

    std::vector<glm::ivec2> outline;
    outline.reserve(static_cast<size_t>(point_count));
    for (int64_t i = 0; i < point_count; ++i) {
        outline.push_back(to_grid(outline_[i], vformat("outline point %d", i)));
    }

    // The core supports only axis-aligned edges; this also rejects repeated consecutive points.
    for (size_t i = 0; i < outline.size(); ++i) {
        const glm::ivec2 a = outline[i];
        const glm::ivec2 b = outline[(i + 1) % outline.size()];
        const int64_t edge = static_cast<int64_t>(i);

        ERR_FAIL_COND_V_MSG(a == b, std::nullopt,
                            vformat("RWRoomPrefab %d: outline edge %d has zero length on the grid (cell %d, %d).", id_,
                                    edge, a.x, a.y));
        ERR_FAIL_COND_V_MSG(a.x != b.x && a.y != b.y, std::nullopt,
                            vformat("RWRoomPrefab %d: outline edge %d (%d, %d)-(%d, %d) is not horizontal or vertical "
                                    "on the grid.",
                                    id_, edge, a.x, a.y, b.x, b.y));
    }

    int64_t twice_area = 0;
    for (size_t i = 0; i < outline.size(); ++i) {
        const glm::ivec2 a = outline[i];
        const glm::ivec2 b = outline[(i + 1) % outline.size()];
        twice_area += int64_t{a.x} * b.y - int64_t{b.x} * a.y;
    }
    ERR_FAIL_COND_V_MSG(twice_area == 0, std::nullopt, vformat("RWRoomPrefab %d: outline has zero area.", id_));

    std::vector<rw::SocketPrefab> sockets;
    std::set<int64_t> seen_ids;

    for (int64_t i = 0; i < sockets_.size(); ++i) {
        Ref<RWSocketPrefab> socket = sockets_[i];
        ERR_FAIL_COND_V_MSG(socket.is_null(), std::nullopt,
                            vformat("RWRoomPrefab %d: socket at index %d is null.", id_, i));

        const int64_t socket_id = socket->get_id();
        ERR_FAIL_COND_V_MSG(socket_id < 0 || socket_id > rw::gd::MAX_CORE_ID, std::nullopt,
                            vformat("RWRoomPrefab %d: socket at index %d has id %d outside [0, %d].", id_, i, socket_id,
                                    rw::gd::MAX_CORE_ID));
        ERR_FAIL_COND_V_MSG(!seen_ids.insert(socket_id).second, std::nullopt,
                            vformat("RWRoomPrefab %d: duplicate socket id %d.", id_, socket_id));

        const glm::ivec2 a = to_grid(socket->get_start(), vformat("socket %d start", socket_id));
        const glm::ivec2 b = to_grid(socket->get_end(), vformat("socket %d end", socket_id));
        ERR_FAIL_COND_V_MSG(a == b, std::nullopt,
                            vformat("RWRoomPrefab %d: socket %d has zero length on the grid.", id_, socket_id));
        ERR_FAIL_COND_V_MSG(
            !segment_on_outline(outline, a, b), std::nullopt,
            vformat("RWRoomPrefab %d: socket %d does not lie on a single outline edge on the grid.", id_, socket_id));

        sockets.push_back({rw::SocketPrefab::Id{static_cast<uint32_t>(socket_id)}, a, b});
    }

    return rw::RoomPrefab{
        .id = rw::RoomPrefab::Id{static_cast<uint32_t>(id_)},
        .role = role_,
        .geometry = rw::RoomGeometry(std::move(outline), std::move(sockets)),
        .support_transformations = support_transformations_,
    };
}

void RWRoomPrefab::_bind_methods() {
    rw::gd::bind_enum<rw::RoomTransform>(get_class_static(), "RoomTransform", true);

    RW_BIND_PROPERTY(RWRoomPrefab, Variant::INT, id, PROPERTY_HINT_RANGE, vformat("0,%d,1", rw::gd::MAX_CORE_ID));
    RW_BIND_ENUM_PROPERTY(RWRoomPrefab, rw::RoomRole, role);
    RW_BIND_FLAGS_PROPERTY(RWRoomPrefab, rw::RoomTransform, support_transformations);
    RW_BIND_PROPERTY(RWRoomPrefab, Variant::ARRAY, outline, PROPERTY_HINT_ARRAY_TYPE, "Vector2");
    RW_BIND_PROPERTY(RWRoomPrefab, Variant::ARRAY, sockets, PROPERTY_HINT_ARRAY_TYPE, "RWSocketPrefab");
    RW_BIND_PROPERTY(RWRoomPrefab, Variant::OBJECT, scene, PROPERTY_HINT_RESOURCE_TYPE, "PackedScene");
}
