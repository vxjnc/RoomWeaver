#pragma once

#include <cstdint>
#include <limits>

#include <godot_cpp/classes/resource.hpp>

#include "generation/models/room/room_role.hpp"
#include "godot/utils/enum_type.hpp"
#include "godot/utils/property_utils.hpp"

namespace rw::gd {
    // Node ids must fit in int32: edges are stored as Vector2i.
    inline constexpr int64_t MAX_FLOW_NODE_ID = std::numeric_limits<int32_t>::max();

    template <> struct EnumInfo<rw::RoomRole> {
        static constexpr const char* name = "RWFlowNode::RoomRole";
    };
}

// A single node of the flow graph.
class RWFlowNode : public godot::Resource {
    GDCLASS(RWFlowNode, godot::Resource)

public:
    // Must fit in int32: edges are stored as Vector2i.
    RW_ACCESSORS(int64_t, id)

    rw::gd::Enum<rw::RoomRole> get_role() const { return role_; }
    void set_role(rw::gd::Enum<rw::RoomRole> value) { role_ = value; }

protected:
    static void _bind_methods();

private:
    rw::RoomRole role_{};
};
