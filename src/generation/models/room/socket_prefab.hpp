#pragma once

#include <UTL/strong_type.hpp>
#include <glm/vec2.hpp>

namespace rw {
    struct SocketPrefab {
        using Id = utl::strong_type::Arithmetic<uint32_t, class SocketPrefabIdTag>;
        Id id;
        glm::ivec2 start;
        glm::ivec2 end;
    };
}
