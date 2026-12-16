#include "decomposition.hpp"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <limits>
#include <optional>
#include <vector>

#include <UTL/assertion.hpp>
#include <boost/graph/boyer_myrvold_planar_test.hpp>
#include <boost/graph/connected_components.hpp>
#include <boost/graph/planar_face_traversal.hpp>
#include <boost/property_map/property_map.hpp>

namespace rw::chains {
    namespace {
        constexpr auto START_ROLE = rw::RoomRole::Start;

        template <typename V> struct SimpleCycleFacesVisitor : boost::planar_face_traversal_visitor {
            std::vector<std::vector<V>> cycles;
            std::vector<V> current_face;

            void begin_face() { current_face.clear(); }

            void next_vertex(V v) { current_face.push_back(v); }

            void end_face() {
                if (current_face.size() < 3) {
                    return;
                }

                auto sorted = current_face;
                std::ranges::sort(sorted);

                if (std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end()) {
                    cycles.push_back(current_face);
                }
            }
        };

        // Covered vertices: flags for checking and a list for tracking coverage order.
        struct Covered {
            explicit Covered(size_t vertex_count) : flags(vertex_count, false) {}

            [[nodiscard]] bool contains(Flow::Vertex v) const { return flags[v]; }
            [[nodiscard]] size_t size() const { return order.size(); }

            void add(Flow::Vertex v) {
                if (!flags[v]) {
                    flags[v] = true;
                    order.push_back(v);
                }
            }

            std::vector<uint8_t> flags;
            std::vector<Flow::Vertex> order;
        };

        // The smallest face containing uncovered nodes (and touching the covered region, except on the first step).
        // A random one is selected among those with equal size.
        std::optional<size_t> pick_cycle(std::span<const std::vector<Flow::Vertex>> cycles, const Covered& covered,
                                         RandomStream& rng) {
            std::vector<size_t> smallest;
            size_t min_size = std::numeric_limits<size_t>::max();

            for (size_t i = 0; i < cycles.size(); ++i) {
                const auto& cycle = cycles[i];

                const bool has_new = std::ranges::any_of(cycle, [&](Flow::Vertex v) { return !covered.contains(v); });
                const bool touches = covered.size() == 0 ||
                                     std::ranges::any_of(cycle, [&](Flow::Vertex v) { return covered.contains(v); });

                if (!has_new || !touches) {
                    continue;
                }

                if (cycle.size() < min_size) {
                    min_size = cycle.size();
                    smallest.clear();
                }

                if (cycle.size() == min_size) {
                    smallest.push_back(i);
                }
            }

            if (smallest.empty()) {
                return std::nullopt;
            }

            return smallest[rng.index(smallest)];
        }

        Flow::Vertex tree_root(const Flow::BoostGraph& graph, const Covered& covered) {
            if (covered.size() == 0) {
                for (Flow::Vertex v = 0; v < boost::num_vertices(graph); ++v) {
                    if (graph[v].role == START_ROLE) {
                        return v;
                    }
                }

                return 0;
            }

            // The earliest covered node with an uncovered neighbor.
            for (const Flow::Vertex v : covered.order) {
                const auto [it, end] = boost::adjacent_vertices(v, graph);

                if (std::any_of(it, end, [&](Flow::Vertex n) { return !covered.contains(n); })) {
                    return v;
                }
            }

            ASSERT(false, "no covered vertex with an uncovered neighbor");
            return 0;
        }

        std::vector<Flow::Vertex> grow_tree(const Flow::BoostGraph& graph, Flow::Vertex root, const Covered& covered,
                                            size_t limit, RandomStream& rng) {
            // The uncovered root (first chain) is included in the chain.
            std::vector<Flow::Vertex> taken;
            if (!covered.contains(root)) {
                taken.push_back(root);
            }

            std::vector<uint8_t> seen(boost::num_vertices(graph), 0);
            seen[root] = true;

            std::deque<Flow::Vertex> queue{root};
            std::vector<Flow::Vertex> neighbors;

            while (!queue.empty() && taken.size() < limit) {
                const Flow::Vertex node = queue.front();
                queue.pop_front();

                neighbors.clear();
                for (auto [it, end] = boost::adjacent_vertices(node, graph); it != end; ++it) {
                    if (!covered.contains(*it) && !seen[*it]) {
                        neighbors.push_back(*it);
                    }
                }

                rng.shuffle(neighbors);

                for (const Flow::Vertex neighbor : neighbors) {
                    if (taken.size() >= limit) {
                        break;
                    }

                    seen[neighbor] = true;
                    taken.push_back(neighbor);
                    queue.push_back(neighbor);
                }
            }

            return taken;
        }

        // Each node must have an adjacent placed node in its queue.
        std::vector<Flow::Vertex> placement_order(const Flow::BoostGraph& graph, std::vector<Flow::Vertex> remaining,
                                                  const Covered& covered) {
            auto placed = covered.flags;

            std::vector<Flow::Vertex> ordered;
            ordered.reserve(remaining.size());

            while (!remaining.empty()) {
                auto next = std::ranges::find_if(remaining, [&](Flow::Vertex n) {
                    const auto [it, end] = boost::adjacent_vertices(n, graph);
                    return std::any_of(it, end, [&](Flow::Vertex m) { return placed[m]; });
                });

                if (next == remaining.end()) {
                    next = remaining.begin();
                }

                placed[*next] = true;
                ordered.push_back(*next);
                remaining.erase(next);
            }

            return ordered;
        }
    }

    std::vector<Chain> decompose(const Flow& flow, RandomStream& rng, int max_tree_size) {
        ASSERT(max_tree_size >= 1, "max_tree_size must be at least 1");

        const auto& graph = flow.graph;

        const auto vertex_count = boost::num_vertices(graph);
        ASSERT(vertex_count > 0, "Flow graph is empty");

        const auto vertex_index = boost::get(boost::vertex_index, graph);

        std::vector<int> component(vertex_count);
        const auto component_count =
            boost::connected_components(graph, boost::make_iterator_property_map(component.begin(), vertex_index));

        ASSERT(component_count == 1, "Flow graph must be connected");

        std::vector<std::vector<Flow::Edge>> embedding(vertex_count);

        auto embedding_map = boost::make_iterator_property_map(embedding.begin(), vertex_index);
        const bool is_planar = boost::boyer_myrvold_planarity_test(
            boost::boyer_myrvold_params::graph = graph, boost::boyer_myrvold_params::embedding = embedding_map);

        ASSERT(is_planar, "Flow graph must be planar");

        const auto edge_index = boost::get(boost::edge_index, graph);

        SimpleCycleFacesVisitor<Flow::Vertex> visitor;
        boost::planar_face_traversal(graph, embedding_map, visitor, edge_index);
        const auto cycles = std::move(visitor.cycles);

        const auto [edges_begin, edges_end] = boost::edges(graph);
        std::vector<Flow::Edge> pending(edges_begin, edges_end);

        std::vector<Chain> chains;
        Covered covered(vertex_count);

        while (covered.size() < vertex_count) {
            ChainKind kind;
            std::vector<Flow::Vertex> nodes;

            if (const auto cycle = pick_cycle(cycles, covered, rng)) {
                kind = ChainKind::Cycle;

                std::vector<Flow::Vertex> fresh;
                for (const Flow::Vertex v : cycles[*cycle]) {
                    if (!covered.contains(v)) {
                        fresh.push_back(v);
                    }
                }

                nodes = placement_order(graph, std::move(fresh), covered);
            }
            else {
                kind = ChainKind::Tree;
                nodes = grow_tree(graph, tree_root(graph, covered), covered, static_cast<size_t>(max_tree_size), rng);
            }

            for (const Flow::Vertex v : nodes) {
                covered.add(v);
            }

            Chain chain{.kind = kind};
            chain.nodes.reserve(nodes.size());
            for (const Flow::Vertex v : nodes) {
                chain.nodes.push_back(static_cast<uint32_t>(v));
            }

            // Edges whose both endpoints are covered by this point are closed by this chain.
            const auto open = std::stable_partition(pending.begin(), pending.end(), [&](const Flow::Edge& e) {
                return covered.contains(boost::source(e, graph)) && covered.contains(boost::target(e, graph));
            });

            for (auto it = pending.begin(); it != open; ++it) {
                chain.edges.emplace_back(static_cast<uint32_t>(boost::source(*it, graph)),
                                         static_cast<uint32_t>(boost::target(*it, graph)));
            }
            pending.erase(pending.begin(), open);

            chains.push_back(std::move(chain));
        }

        return chains;
    }
}
