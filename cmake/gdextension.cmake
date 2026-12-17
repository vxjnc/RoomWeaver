function(add_gdextension TARGET)
    cmake_parse_arguments(ARG "" "CORE" "SOURCES" ${ARGN})

    set(gdextension_target "${TARGET}")

    add_library(${gdextension_target} STATIC ${ARG_SOURCES})
    target_link_libraries(${gdextension_target} PRIVATE ${ARG_CORE} godot-cpp)

    get_target_property(suffix   godot-cpp GODOTCPP_SUFFIX)
    get_target_property(platform godot-cpp GODOTCPP_PLATFORM)

    set(out_dir "$<1:${PROJECT_SOURCE_DIR}/project/addons/room_weaver/bin/${platform}>")
    set_target_properties(${gdextension_target} PROPERTIES
        OUTPUT_NAME "${gdextension_target}${suffix}"
        LIBRARY_OUTPUT_DIRECTORY "${out_dir}"
        RUNTIME_OUTPUT_DIRECTORY "${out_dir}"
    )
endfunction()
