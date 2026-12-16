#include "flow.hpp"

#include <algorithm>
#include <cstdint>
#include <set>
#include <unordered_map>
#include <utility>

#include <magic_enum/magic_enum.hpp>

using namespace godot;

namespace {
    bool is_valid_role(rw::RoomRole role) { return role != rw::RoomRole::Count && magic_enum::enum_contains(role); }
    bool is_valid_id(int64_t id) { return id >= 0 && id <= rw::gd::MAX_FLOW_NODE_ID; }
}

bool RWFlow::has_node(int64_t id) const {
    for (int64_t i = 0; i < nodes_.size(); ++i) {
        Ref<RWFlowNode> node = nodes_[i];
        if (node.is_valid() && node->get_id() == id) {
            return true;
        }
    }
    return false;
}

int64_t RWFlow::add_node(rw::gd::Enum<rw::RoomRole> role, int64_t id) {
    ERR_FAIL_COND_V_MSG(!is_valid_role(role), -1, "RWFlow.add_node: invalid room role.");

    if (id < 0) {
        int64_t next = 0;
        for (int64_t i = 0; i < nodes_.size(); ++i) {
            Ref<RWFlowNode> node = nodes_[i];
            if (node.is_valid()) {
                next = std::max(next, node->get_id() + 1);
            }
        }
        id = next;
    }

    ERR_FAIL_COND_V_MSG(!is_valid_id(id), -1,
                        vformat("RWFlow.add_node: id %d is out of range [0, %d].", id, rw::gd::MAX_FLOW_NODE_ID));
    ERR_FAIL_COND_V_MSG(has_node(id), -1, vformat("RWFlow.add_node: node with id %d already exists.", id));

    Ref<RWFlowNode> node;
    node.instantiate();
    node->set_id(id);
    node->set_role(role);
    nodes_.push_back(node);

    emit_changed();
    return id;
}

bool RWFlow::connect_nodes(int64_t id_a, int64_t id_b) {
    ERR_FAIL_COND_V_MSG(id_a == id_b, false, vformat("RWFlow.connect_nodes: node %d cannot connect to itself.", id_a));
    ERR_FAIL_COND_V_MSG(!has_node(id_a), false, vformat("RWFlow.connect_nodes: node %d does not exist.", id_a));
    ERR_FAIL_COND_V_MSG(!has_node(id_b), false, vformat("RWFlow.connect_nodes: node %d does not exist.", id_b));

    for (int64_t i = 0; i < edges_.size(); ++i) {
        const Vector2i edge = edges_[i];
        const bool same = (edge.x == id_a && edge.y == id_b) || (edge.x == id_b && edge.y == id_a);
        ERR_FAIL_COND_V_MSG(same, false, vformat("RWFlow.connect_nodes: edge %d-%d already exists.", id_a, id_b));
    }

    edges_.push_back(Vector2i(static_cast<int32_t>(id_a), static_cast<int32_t>(id_b)));

    emit_changed();
    return true;
}

std::optional<rw::Flow> RWFlow::to_core() const {
    rw::Flow flow;
    std::unordered_map<int64_t, rw::Flow::Vertex> vertex_of;

    for (int64_t i = 0; i < nodes_.size(); ++i) {
        Ref<RWFlowNode> node = nodes_[i];
        ERR_FAIL_COND_V_MSG(node.is_null(), std::nullopt, vformat("RWFlow: node at index %d is null.", i));

        const int64_t id = node->get_id();
        ERR_FAIL_COND_V_MSG(
            !is_valid_id(id), std::nullopt,
            vformat("RWFlow: node at index %d has id %d outside [0, %d].", i, id, rw::gd::MAX_FLOW_NODE_ID));
        ERR_FAIL_COND_V_MSG(!is_valid_role(node->get_role()), std::nullopt,
                            vformat("RWFlow: node %d has an invalid role.", id));
        ERR_FAIL_COND_V_MSG(vertex_of.contains(id), std::nullopt, vformat("RWFlow: duplicate node id %d.", id));

        vertex_of.emplace(id, flow.add_node(rw::FlowNode::Id{static_cast<uint32_t>(id)}, node->get_role()));
    }

    std::set<std::pair<int64_t, int64_t>> seen;

    for (int64_t i = 0; i < edges_.size(); ++i) {
        const Vector2i edge = edges_[i];

        ERR_FAIL_COND_V_MSG(edge.x == edge.y, std::nullopt,
                            vformat("RWFlow: edge at index %d connects node %d to itself.", i, edge.x));

        const auto a = vertex_of.find(edge.x);
        const auto b = vertex_of.find(edge.y);
        ERR_FAIL_COND_V_MSG(a == vertex_of.end() || b == vertex_of.end(), std::nullopt,
                            vformat("RWFlow: edge %d-%d refers to a node that does not exist.", edge.x, edge.y));

        const std::pair<int64_t, int64_t> key{std::min(edge.x, edge.y), std::max(edge.x, edge.y)};
        ERR_FAIL_COND_V_MSG(!seen.insert(key).second, std::nullopt,
                            vformat("RWFlow: duplicate edge %d-%d (edges are undirected).", edge.x, edge.y));

        flow.add_edge(a->second, b->second);
    }

    return flow;
}

void RWFlow::_bind_methods() {
    ClassDB::bind_method(D_METHOD("add_node", "role", "id"), &RWFlow::add_node, DEFVAL(-1));
    ClassDB::bind_method(D_METHOD("connect_nodes", "id_a", "id_b"), &RWFlow::connect_nodes);

    RW_BIND_PROPERTY(RWFlow, Variant::ARRAY, nodes, PROPERTY_HINT_ARRAY_TYPE, "RWFlowNode");
    RW_BIND_PROPERTY(RWFlow, Variant::ARRAY, edges, PROPERTY_HINT_ARRAY_TYPE, "Vector2i");
}
