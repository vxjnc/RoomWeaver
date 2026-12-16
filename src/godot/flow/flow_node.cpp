#include "flow_node.hpp"

#include "godot/utils/enum_utils.hpp"

using namespace godot;

void RWFlowNode::_bind_methods() {
    rw::gd::bind_enum<rw::RoomRole>(get_class_static(), "RoomRole");

    RW_BIND_PROPERTY(RWFlowNode, Variant::INT, id, PROPERTY_HINT_RANGE, vformat("0,%d,1", rw::gd::MAX_FLOW_NODE_ID));
    RW_BIND_ENUM_PROPERTY(RWFlowNode, rw::RoomRole, role);
}
