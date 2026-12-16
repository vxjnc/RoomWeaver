#include "generator.hpp"

#include <bit>
#include <cmath>
#include <limits>
#include <utility>

#include <boost/graph/adjacency_list.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <magic_enum/magic_enum.hpp>

#include "generation/generator/rooms/placement.hpp"
#include "godot/utils/property_utils.hpp"

using namespace godot;

namespace {
    constexpr double CELL_SIZE_TOLERANCE = 1e-9;

    // Underlying value of a utl strong type (the one place to adjust if the accessor differs).
    template <typename Id> int64_t raw(const Id& id) { return static_cast<int64_t>(id.get()); }

    // The conditions the core checks with ASSERT, plus a few that would make the search meaningless.
    bool validate_config(const rw::GeneratorConfig& config, const rw::SearchLimits& limits) {
        ERR_FAIL_COND_V_MSG(config.min_room_distance < 0, false,
                            "RWGenerator: room_min_distance must not be negative.");
        ERR_FAIL_COND_V_MSG(config.min_room_distance > config.min_corridor_length, false,
                            "RWGenerator: room_min_distance must not exceed corridor_min_length.");
        ERR_FAIL_COND_V_MSG(config.min_corridor_length > config.max_corridor_length, false,
                            "RWGenerator: corridor_min_length must not exceed corridor_max_length.");
        ERR_FAIL_COND_V_MSG(config.corridor_width < 1, false, "RWGenerator: corridor_width must be at least 1.");
        ERR_FAIL_COND_V_MSG(config.max_tree_size < 1, false, "RWGenerator: search_max_tree_size must be at least 1.");
        ERR_FAIL_COND_V_MSG(config.max_attempts < 1, false, "RWGenerator: search_max_attempts must be at least 1.");
        ERR_FAIL_COND_V_MSG(limits.max_iterations < 1, false, "RWGenerator: limits_max_iterations must be at least 1.");
        return true;
    }
}

RWGenerator::RWGenerator() { on_config_changed_ = callable_mp(this, &RWGenerator::reset_cache); }

RWGenerator::~RWGenerator() { disconnect_config(); }

void RWGenerator::disconnect_config() {
    if (config_.is_valid() && config_->is_connected("changed", on_config_changed_)) {
        config_->disconnect("changed", on_config_changed_);
    }
}

void RWGenerator::set_config(Ref<RWGeneratorConfig> value) {
    if (config_ == value) {
        return;
    }

    disconnect_config();
    config_ = value;
    if (config_.is_valid()) {
        config_->connect("changed", on_config_changed_);
    }

    reset_cache();
}

void RWGenerator::set_prefabs(TypedArray<RWRoomPrefab> value) {
    prefabs_ = std::move(value);
    reset_cache();
}

void RWGenerator::reset_cache() {
    generator_.reset();
    core_prefabs_.clear();
    prefab_index_.clear();
}

bool RWGenerator::build_generator() {
    ERR_FAIL_COND_V_MSG(config_.is_null(), false, "RWGenerator: config is not set.");
    ERR_FAIL_COND_V_MSG(prefabs_.is_empty(), false, "RWGenerator: prefabs is empty.");
    if (!validate_config(config_->core_config(), config_->core_limits())) {
        return false;
    }

    std::vector<rw::RoomPrefab> core_prefabs;
    std::unordered_map<uint32_t, size_t> index;
    double cell_size = 1.0;

    core_prefabs.reserve(static_cast<size_t>(prefabs_.size()));

    for (int64_t i = 0; i < prefabs_.size(); ++i) {
        const Ref<RWRoomPrefab> prefab = prefabs_[i];
        ERR_FAIL_COND_V_MSG(prefab.is_null(), false, vformat("RWGenerator: prefab at index %d is null.", i));

        std::optional<rw::RoomPrefab> core = prefab->to_core();
        ERR_FAIL_COND_V_MSG(!core.has_value(), false, vformat("RWGenerator: prefab at index %d is invalid.", i));

        const uint32_t id = raw(core->id);
        ERR_FAIL_COND_V_MSG(!index.emplace(id, core_prefabs.size()).second, false,
                            vformat("RWGenerator: duplicate prefab id %d (index %d).", static_cast<int64_t>(id), i));

        if (i == 0) {
            cell_size = prefab->get_cell_size();
        }
        ERR_FAIL_COND_V_MSG(std::abs(prefab->get_cell_size() - cell_size) > CELL_SIZE_TOLERANCE, false,
                            vformat("RWGenerator: prefab at index %d has cell_size %s, but the first prefab has %s. "
                                    "All prefabs must use the same cell size.",
                                    i, prefab->get_cell_size(), cell_size));

        core_prefabs.push_back(std::move(*core));
    }

    generator_ = std::make_unique<rw::Generator>(core_prefabs, config_->core_config());
    core_prefabs_ = std::move(core_prefabs);
    prefab_index_ = std::move(index);
    cell_size_ = cell_size;
    return true;
}

Ref<RWLayout> RWGenerator::convert_layout(const rw::Layout& layout) const {
    glm::ivec2 low{std::numeric_limits<int>::max()};
    glm::ivec2 high{std::numeric_limits<int>::lowest()};
    bool has_points = false;
    const auto extend = [&](glm::ivec2 point) {
        low = glm::min(low, point);
        high = glm::max(high, point);
        has_points = true;
    };

    TypedArray<RWPlacedRoom> rooms;
    std::unordered_map<int64_t, glm::ivec2> positions;

    for (const rw::PlacedRoom& room : layout.rooms) {
        ERR_FAIL_COND_V_MSG(!room.role.has_value(), Ref<RWLayout>(), "RWGenerator: a placed room has no role.");

        const auto prefab = prefab_index_.find(static_cast<uint32_t>(raw(room.prefab_id)));
        ERR_FAIL_COND_V_MSG(prefab == prefab_index_.end(), Ref<RWLayout>(),
                            vformat("RWGenerator: unknown prefab id %d in the layout.", raw(room.prefab_id)));
        const rw::RoomGeometry& source = core_prefabs_[prefab->second].geometry;

        Ref<RWPlacedRoom> placed;
        placed.instantiate();

        placed->set_node_id(raw(room.node_id));
        placed->set_prefab_id(raw(room.prefab_id));
        placed->set_role(*room.role);
        placed->set_cell_size(cell_size_);

        const glm::ivec2 position = room.position();
        positions.emplace(raw(room.node_id), position);
        placed->set_position(Vector2i(position.x, position.y));

        // The transform: mirror first, then rotate (see RoomGeometry::transform_room_geometry).
        const auto bits = std::to_underlying(room.transform);
        const auto rotation = bits & std::to_underlying(rw::ROTATIONS_MASK);
        placed->set_rotation_degrees(static_cast<int64_t>(std::countr_zero(rotation)) * 90);
        placed->set_mirrored_x((bits & std::to_underlying(rw::RoomTransform::MirrorX)) != 0);

        // Where the origin of the prefab scene lands once the geometry is normalized and moved to `position`.
        const glm::ivec2 offset = source.transform_offset(room.transform);
        placed->set_scene_origin(Vector2i(position.x + offset.x, position.y + offset.y));

        PackedVector2Array outline;
        glm::ivec2 room_low{std::numeric_limits<int>::max()};
        glm::ivec2 room_high{std::numeric_limits<int>::lowest()};
        for (const glm::ivec2 point : room.world_outline()) {
            outline.push_back(Vector2(point.x, point.y));
            room_low = glm::min(room_low, point);
            room_high = glm::max(room_high, point);
            extend(point);
        }
        placed->set_world_outline(outline);
        placed->set_bounds(Rect2i(room_low.x, room_low.y, room_high.x - room_low.x, room_high.y - room_low.y));

        PackedInt64Array socket_ids;
        PackedVector2Array socket_points;
        for (const rw::SocketPrefab& socket : room.geometry.sockets()) {
            const auto [start, end] = room.socket_segment(socket.id);
            socket_ids.push_back(raw(socket.id));
            socket_points.push_back(Vector2(start.x, start.y));
            socket_points.push_back(Vector2(end.x, end.y));
        }
        placed->set_socket_ids(socket_ids);
        placed->set_socket_points(socket_points);

        rooms.push_back(placed);
    }

    TypedArray<RWPlacedConnection> connections;

    for (const rw::PlacedConnection& connection : layout.connections) {
        ERR_FAIL_COND_V_MSG(!connection.door_a || !connection.door_b || !connection.outline, Ref<RWLayout>(),
                            vformat("RWGenerator: the connection %d-%d has no corridor.", raw(connection.room_a_id),
                                    raw(connection.room_b_id)));

        const auto position_a = positions.find(raw(connection.room_a_id));
        const auto position_b = positions.find(raw(connection.room_b_id));
        ERR_FAIL_COND_V_MSG(position_a == positions.end() || position_b == positions.end(), Ref<RWLayout>(),
                            vformat("RWGenerator: the connection %d-%d refers to a room that is not in the layout.",
                                    raw(connection.room_a_id), raw(connection.room_b_id)));

        // Doors are in each room's local coordinates; the layout stores them in world coordinates.
        const auto to_world = [](const std::pair<glm::ivec2, glm::ivec2>& door, glm::ivec2 position) {
            return std::pair{door.first + position, door.second + position};
        };
        const auto door_a = to_world(*connection.door_a, position_a->second);
        const auto door_b = to_world(*connection.door_b, position_b->second);

        Ref<RWPlacedConnection> placed;
        placed.instantiate();

        placed->set_room_a_id(raw(connection.room_a_id));
        placed->set_socket_a_id(raw(connection.socket_a_id));
        placed->set_room_b_id(raw(connection.room_b_id));
        placed->set_socket_b_id(raw(connection.socket_b_id));
        placed->set_corridor_length(connection.corridor_length);
        placed->set_door_a_start(Vector2i(door_a.first.x, door_a.first.y));
        placed->set_door_a_end(Vector2i(door_a.second.x, door_a.second.y));
        placed->set_door_b_start(Vector2i(door_b.first.x, door_b.first.y));
        placed->set_door_b_end(Vector2i(door_b.second.x, door_b.second.y));

        PackedVector2Array outline;
        for (const glm::ivec2 point : *connection.outline) {
            outline.push_back(Vector2(point.x, point.y));
            extend(point);
        }
        placed->set_outline(outline);

        connections.push_back(placed);
    }

    Ref<RWLayout> result;
    result.instantiate();
    result->set_rooms(rooms);
    result->set_connections(connections);
    result->set_cell_size(cell_size_);
    if (has_points) {
        result->set_bounds(Rect2i(low.x, low.y, high.x - low.x, high.y - low.y));
    }
    return result;
}

Ref<RWGenerationResult> RWGenerator::generate(const Ref<RWFlow>& flow_resource, int64_t seed) {
    ERR_FAIL_COND_V_MSG(flow_resource.is_null(), Ref<RWGenerationResult>(), "RWGenerator.generate: flow is null.");

    if (!generator_ && !build_generator()) {
        return Ref<RWGenerationResult>();
    }

    const std::optional<rw::Flow> flow = flow_resource->to_core();
    if (!flow.has_value()) {
        return Ref<RWGenerationResult>();
    }

    // Report a flow node that no prefab can serve, instead of a silent "nothing found".
    for (size_t vertex = 0; vertex < boost::num_vertices(flow->graph); ++vertex) {
        const auto options = rw::prefab_options(flow->graph, static_cast<uint32_t>(vertex), core_prefabs_);
        const rw::FlowNode& node = flow->graph[vertex];
        const std::string_view role = magic_enum::enum_name(node.role);

        ERR_FAIL_COND_V_MSG(options.empty(), Ref<RWGenerationResult>(),
                            vformat("RWGenerator.generate: no prefab fits flow node %d (role %s, %d connections).",
                                    raw(node.id), String::utf8(role.data(), static_cast<int64_t>(role.size())),
                                    static_cast<int64_t>(boost::degree(vertex, flow->graph))));
    }

    rw::RandomStream rng(static_cast<uint64_t>(seed));
    const rw::GenerationResult generated = generator_->generate(*flow, rng, config_->core_limits());

    Ref<RWGenerationResult> result;
    result.instantiate();
    result->set_seed(seed);
    result->set_iterations(generated.iterations);
    result->set_stop_reason(generated.reason);

    if (generated.layout.has_value()) {
        const Ref<RWLayout> layout = convert_layout(*generated.layout);
        ERR_FAIL_COND_V(layout.is_null(), Ref<RWGenerationResult>());
        result->set_layout(layout);
    }

    return result;
}

void RWGenerator::_bind_methods() {
    ClassDB::bind_method(D_METHOD("generate", "flow", "seed"), &RWGenerator::generate);
    ClassDB::bind_method(D_METHOD("reset_cache"), &RWGenerator::reset_cache);

    RW_BIND_PROPERTY(RWGenerator, Variant::OBJECT, config, PROPERTY_HINT_RESOURCE_TYPE, "RWGeneratorConfig");
    RW_BIND_PROPERTY(RWGenerator, Variant::ARRAY, prefabs, PROPERTY_HINT_ARRAY_TYPE, "RWRoomPrefab");
}
