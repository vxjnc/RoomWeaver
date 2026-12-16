#pragma once

#include <cstdint>
#include <optional>

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "generation/models/flow/flow.hpp"
#include "godot/flow/flow_node.hpp"
#include "godot/utils/property_utils.hpp"

// Flow graph: nodes and undirected edges between them (by node id).
class RWFlow : public godot::Resource {
    GDCLASS(RWFlow, godot::Resource)

public:
    RW_ACCESSORS(godot::TypedArray<RWFlowNode>, nodes)
    RW_ACCESSORS(godot::TypedArray<godot::Vector2i>, edges)

    // Adds a node and returns its id. id < 0 means "assign the next free id". Returns -1 on error.
    int64_t add_node(rw::gd::Enum<rw::RoomRole> role, int64_t id = -1);

    // Adds an edge between two existing nodes. Returns false on error.
    bool connect_nodes(int64_t id_a, int64_t id_b);

    // Validates the flow and builds the core graph. Reports errors and returns nullopt if the flow is invalid.
    [[nodiscard]] std::optional<rw::Flow> to_core() const;

protected:
    static void _bind_methods();

private:
    [[nodiscard]] bool has_node(int64_t id) const;
};
