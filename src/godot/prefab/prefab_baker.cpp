#include "prefab_baker.hpp"

#include <cmath>
#include <vector>

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node2d.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "godot/room_scene/room_info.hpp"
#include "godot/room_scene/room_outline.hpp"
#include "godot/room_scene/room_socket.hpp"

using namespace godot;

namespace {
    // Allowed distance from a grid point, in cells, before a warning is reported.
    constexpr double GRID_TOLERANCE = 0.001;

    struct SceneContents {
        RWRoomInfo* info = nullptr;
        RWRoomOutline* outline = nullptr;
        std::vector<RWRoomSocket*> sockets; // In depth-first order.
        int info_count = 0;
        int outline_count = 0;
    };

    void collect(Node* node, SceneContents& contents) {
        if (auto* info = Object::cast_to<RWRoomInfo>(node)) {
            contents.info = contents.info ? contents.info : info;
            ++contents.info_count;
        }
        else if (auto* outline = Object::cast_to<RWRoomOutline>(node)) {
            contents.outline = contents.outline ? contents.outline : outline;
            ++contents.outline_count;
        }
        else if (auto* socket = Object::cast_to<RWRoomSocket>(node)) {
            contents.sockets.push_back(socket);
        }

        for (int64_t i = 0; i < node->get_child_count(); ++i) {
            collect(node->get_child(i), contents);
        }
    }

    // Transform from the node's local space to the scene root's space (the root's own transform is ignored).
    bool transform_to_root(Node* node, Node* root, Transform2D& result) {
        Transform2D transform;

        for (Node* current = node; current != nullptr && current != root; current = current->get_parent()) {
            ERR_FAIL_COND_V_MSG(Object::cast_to<Control>(current) != nullptr, false,
                                vformat("RWPrefabBaker: Control node '%s' in the path to '%s' is not supported.",
                                        String(root->get_path_to(current)), String(root->get_path_to(node))));

            if (auto* node_2d = Object::cast_to<Node2D>(current)) {
                transform = node_2d->get_transform() * transform;
            }
        }

        result = transform;
        return true;
    }

    Vector2i to_cell(const Transform2D& transform, Vector2 local, double cell_size, Node* root, Node* node) {
        const Vector2 point = transform.xform(local);
        const double x = point.x / cell_size;
        const double y = point.y / cell_size;
        const double rounded_x = std::round(x);
        const double rounded_y = std::round(y);

        if (std::abs(x - rounded_x) > GRID_TOLERANCE || std::abs(y - rounded_y) > GRID_TOLERANCE) {
            WARN_PRINT(vformat("RWPrefabBaker: a point of '%s' is off the grid (%s, %s cells); rounded to (%s, %s).",
                               String(root->get_path_to(node)), x, y, rounded_x, rounded_y));
        }

        return Vector2i(static_cast<int32_t>(rounded_x), static_cast<int32_t>(rounded_y));
    }

    struct NodeGuard {
        Node* node;
        ~NodeGuard() { memdelete(node); }
    };

    Ref<RWRoomPrefab> bake_tree(Node* root, const Ref<PackedScene>& scene, int64_t id) {
        const String scene_name = scene->get_path();

        SceneContents contents;
        collect(root, contents);

        ERR_FAIL_COND_V_MSG(contents.info_count != 1, Ref<RWRoomPrefab>(),
                            vformat("RWPrefabBaker: '%s' must contain exactly one RWRoomInfo, found %d.", scene_name,
                                    contents.info_count));
        ERR_FAIL_COND_V_MSG(contents.outline_count != 1, Ref<RWRoomPrefab>(),
                            vformat("RWPrefabBaker: '%s' must contain exactly one RWRoomOutline, found %d.", scene_name,
                                    contents.outline_count));

        const double cell_size = contents.info->get_cell_size();
        ERR_FAIL_COND_V_MSG(cell_size <= 0.0, Ref<RWRoomPrefab>(),
                            vformat("RWPrefabBaker: '%s' has cell_size <= 0.", scene_name));

        Ref<RWRoomPrefab> prefab;
        prefab.instantiate();
        prefab->set_id(id);
        prefab->set_role(contents.info->get_role());
        prefab->set_support_transformations(contents.info->get_support_transformations());
        prefab->set_scene(scene);
        prefab->set_cell_size(cell_size);

        // Outline
        Transform2D outline_transform;
        if (!transform_to_root(contents.outline, root, outline_transform)) {
            return Ref<RWRoomPrefab>();
        }

        const PackedVector2Array polygon = contents.outline->get_polygon();
        const Vector2 outline_offset = contents.outline->get_offset();

        TypedArray<Vector2i> outline;
        for (int64_t i = 0; i < polygon.size(); ++i) {
            outline.push_back(
                to_cell(outline_transform, polygon[i] + outline_offset, cell_size, root, contents.outline));
        }
        prefab->set_outline(outline);

        // Sockets: ids follow the depth-first order of the scene tree.
        TypedArray<RWSocketPrefab> sockets;
        for (size_t i = 0; i < contents.sockets.size(); ++i) {
            RWRoomSocket* socket_node = contents.sockets[i];

            const PackedVector2Array points = socket_node->get_points();
            ERR_FAIL_COND_V_MSG(points.size() != 2, Ref<RWRoomPrefab>(),
                                vformat("RWPrefabBaker: socket '%s' must have exactly 2 points, found %d.",
                                        String(root->get_path_to(socket_node)), points.size()));

            Transform2D socket_transform;
            if (!transform_to_root(socket_node, root, socket_transform)) {
                return Ref<RWRoomPrefab>();
            }

            Ref<RWSocketPrefab> socket;
            socket.instantiate();
            socket->set_id(static_cast<int64_t>(i));
            socket->set_start(to_cell(socket_transform, points[0], cell_size, root, socket_node));
            socket->set_end(to_cell(socket_transform, points[1], cell_size, root, socket_node));
            sockets.push_back(socket);
        }
        prefab->set_sockets(sockets);

        // Full validation now, so errors surface at bake time instead of generation time.
        ERR_FAIL_COND_V_MSG(!prefab->to_core().has_value(), Ref<RWRoomPrefab>(),
                            vformat("RWPrefabBaker: '%s' produced an invalid prefab.", scene_name));

        return prefab;
    }
}

Ref<RWRoomPrefab> RWPrefabBaker::bake(const Ref<PackedScene>& scene, int64_t id) {
    ERR_FAIL_COND_V_MSG(scene.is_null(), Ref<RWRoomPrefab>(), "RWPrefabBaker.bake: scene is null.");
    ERR_FAIL_COND_V_MSG(id < 0 || id > rw::gd::MAX_CORE_ID, Ref<RWRoomPrefab>(),
                        vformat("RWPrefabBaker.bake: id %d is out of range [0, %d].", id, rw::gd::MAX_CORE_ID));

    Node* root = scene->instantiate();
    ERR_FAIL_NULL_V_MSG(root, Ref<RWRoomPrefab>(),
                        vformat("RWPrefabBaker.bake: could not instantiate '%s'.", scene->get_path()));

    // The instance is never added to a tree, so _ready is not called and nothing else holds it.
    NodeGuard guard{root};
    return bake_tree(root, scene, id);
}

TypedArray<RWRoomPrefab> RWPrefabBaker::bake_all(const TypedArray<PackedScene>& scenes) {
    TypedArray<RWRoomPrefab> result;

    for (int64_t i = 0; i < scenes.size(); ++i) {
        const Ref<PackedScene> scene = scenes[i];
        const Ref<RWRoomPrefab> prefab = bake(scene, i);

        ERR_FAIL_COND_V_MSG(prefab.is_null(), TypedArray<RWRoomPrefab>(),
                            vformat("RWPrefabBaker.bake_all: scene at index %d failed to bake.", i));

        result.push_back(prefab);
    }

    return result;
}

void RWPrefabBaker::_bind_methods() {
    ClassDB::bind_static_method(get_class_static(), D_METHOD("bake", "scene", "id"), &RWPrefabBaker::bake);
    ClassDB::bind_static_method(get_class_static(), D_METHOD("bake_all", "scenes"), &RWPrefabBaker::bake_all);
}
