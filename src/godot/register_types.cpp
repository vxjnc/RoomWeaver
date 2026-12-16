#include "register_types.hpp"

#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "godot/flow/flow.hpp"
#include "godot/generator/generator.hpp"
#include "godot/generator_config/generator_config.hpp"
#include "godot/layout/generation_result.hpp"
#include "godot/layout/layout.hpp"
#include "godot/layout/placed_connection.hpp"
#include "godot/layout/placed_room.hpp"
#include "godot/prefab/prefab_baker.hpp"
#include "godot/prefab/room_prefab.hpp"
#include "godot/room_scene/room_info.hpp"
#include "godot/room_scene/room_outline.hpp"
#include "godot/room_scene/room_socket.hpp"

using namespace godot;

void initialize_gdextension_types(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    GDREGISTER_CLASS(RWGeneratorConfig)

    GDREGISTER_CLASS(RWFlowNode)
    GDREGISTER_CLASS(RWFlow)

    GDREGISTER_CLASS(RWSocketPrefab)
    GDREGISTER_CLASS(RWRoomPrefab)

    GDREGISTER_CLASS(RWRoomInfo)
    GDREGISTER_CLASS(RWRoomOutline)
    GDREGISTER_CLASS(RWRoomSocket)

    GDREGISTER_ABSTRACT_CLASS(RWPrefabBaker)

    GDREGISTER_CLASS(RWPlacedRoom)
    GDREGISTER_CLASS(RWPlacedConnection)

    GDREGISTER_CLASS(RWLayout)
    GDREGISTER_CLASS(RWGenerationResult)

    GDREGISTER_CLASS(RWGenerator)
}

void uninitialize_gdextension_types(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
}

extern "C" {
// Initialization
GDExtensionBool GDE_EXPORT room_weaver_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
                                                    GDExtensionClassLibraryPtr p_library,
                                                    GDExtensionInitialization* r_initialization) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);
    init_obj.register_initializer(initialize_gdextension_types);
    init_obj.register_terminator(uninitialize_gdextension_types);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}
