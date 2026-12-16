#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "generation/models/flow/flow.hpp"
#include "random/rng.hpp"

namespace rw::chains {
    enum class ChainKind {
        Cycle,
        Tree,
    };

    struct Chain {
        ChainKind kind;

        // Flow vertex indices: new chain nodes in placement order.
        std::vector<uint32_t> nodes;

        // Corridors whose both endpoints are covered by the end of the chain (vertex indices).
        std::vector<std::pair<uint32_t, uint32_t>> edges;
    };

    std::vector<Chain> decompose(const Flow& flow, RandomStream& rng, int max_tree_size = 3);
}
