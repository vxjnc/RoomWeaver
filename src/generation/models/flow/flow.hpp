#pragma once

#include <UTL/assertion.hpp>
#include <UTL/strong_type.hpp>
#include <boost/graph/adjacency_list.hpp>
#include <magic_enum/magic_enum.hpp>

#include "generation/models/room/room_role.hpp"

namespace rw {
    struct FlowNode {
        using Id = utl::strong_type::Arithmetic<uint32_t, class FlowNodeIdTag>;
        Id id;
        rw::RoomRole role;
    };

    struct Flow {
        using BoostGraph = boost::adjacency_list<boost::vecS, boost::vecS, boost::undirectedS, FlowNode,
                                                 boost::property<boost::edge_index_t, size_t>>;
        using Vertex = boost::graph_traits<BoostGraph>::vertex_descriptor;
        using Edge = boost::graph_traits<BoostGraph>::edge_descriptor;

        BoostGraph graph;

        Vertex add_node(FlowNode::Id node_id, rw::RoomRole role) {
            ASSERT(std::none_of(boost::vertices(graph).first, boost::vertices(graph).second,
                                [&](Vertex v) { return graph[v].id == node_id; }),
                   "Vertex with this node_id already exists");
            return boost::add_vertex(FlowNode{node_id, role}, graph);
        }

        // edge_index must be consecutive, starting from zero: planar_face_traversal requires it.
        void add_edge(Vertex a, Vertex b) {
            ASSERT(a != b, "Flow edge must connect two different nodes");
            ASSERT(!boost::edge(a, b, graph).second, "Flow edge already exists");
            boost::add_edge(a, b, boost::property<boost::edge_index_t, size_t>{boost::num_edges(graph)}, graph);
        }
    };
}
