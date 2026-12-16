#include "energy.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include <boost/graph/adjacency_list.hpp>

#include "generation/generator/geometry/geometry_ops.hpp"

namespace rw {
    namespace {
        bool is_connected(std::span<const GenConnection> connections, uint32_t a, uint32_t b) {
            return std::ranges::any_of(connections, [&](const GenConnection& c) {
                return (c.node_a == a && c.node_b == b) || (c.node_a == b && c.node_b == a);
            });
        }
    }

    EnergyModel::EnergyModel(const Flow::BoostGraph& graph, ConfigSpaceBuilder& builder, int min_room_distance,
                             EnergyWeights weights)
        : graph_(graph), builder_(builder), min_room_distance_(min_room_distance), weights_(weights) {}

    double EnergyModel::connection_distance(const GenRoom& a, const GenRoom& b) {
        const ConfigSpace& space = builder_.pair(*a.variant, *b.variant);

        if (space.empty()) {
            return weights_.unreachable;
        }

        const glm::ivec2 shift = b.position - a.position;

        int distance = std::numeric_limits<int>::max();
        for (const auto& [offset, links] : space) {
            distance = std::min(distance, std::abs(shift.x - offset.x) + std::abs(shift.y - offset.y));
        }

        // Shift is valid, but sockets are occupied: minimum penalty.
        return static_cast<double>(std::max(1, distance));
    }

    double EnergyModel::pair_energy(const GenRoom& a, const GenRoom& b, std::span<const GenConnection> connections) {
        const RoomGeometry& geometry_a = a.variant->geometry;
        const RoomGeometry& geometry_b = b.variant->geometry;

        const glm::ivec2 shift = b.position - a.position;
        const Rect2i rect_a = Rect2i::bounding(geometry_a.outline());
        const Rect2i rect_b = Rect2i::bounding(geometry_b.outline());
        const double box_gap2 = rect_a.distance2({rect_b.position + shift, rect_b.size});

        double energy = 0.0;

        if (box_gap2 == 0.0) {
            energy += weights_.overlap * overlap_area(geometry_a, geometry_b, shift);
        }

        if (boost::edge(a.node, b.node, graph_).second && !is_connected(connections, a.node, b.node)) {
            energy += weights_.connection * connection_distance(a, b);
        }

        if (box_gap2 < min_room_distance_ * min_room_distance_) {
            const double gap = polygon_distance(geometry_a, geometry_b, shift);
            energy += weights_.distance * std::max(0.0, min_room_distance_ - gap);
        }

        return energy;
    }

    double EnergyModel::room_energy(const GenLayout& layout, uint32_t node) {
        const GenRoom* room = layout.find(node);

        double energy = 0.0;
        for (const GenRoom& other : layout.rooms) {
            if (other.node != node) {
                energy += pair_energy(*room, other, layout.connections);
            }
        }

        return energy;
    }

    double EnergyModel::layout_energy(const GenLayout& layout) {
        double energy = 0.0;

        for (size_t i = 0; i < layout.rooms.size(); ++i) {
            for (size_t j = i + 1; j < layout.rooms.size(); ++j) {
                energy += pair_energy(layout.rooms[i], layout.rooms[j], layout.connections);
            }
        }

        return energy;
    }
}
