function(add_gdextension TARGET)
    cmake_parse_arguments(ARG "" "CORE" "SOURCES" ${ARGN})

    add_library(${TARGET} SHARED ${ARG_SOURCES})
    target_link_libraries(${TARGET} PRIVATE ${ARG_CORE})

    get_target_property(suffix   godot-cpp GODOTCPP_SUFFIX)
    get_target_property(platform godot-cpp GODOTCPP_PLATFORM)

    set(out_dir "$<1:${PROJECT_SOURCE_DIR}/project/addons/room_weaver/bin/${platform}>")
    set_target_properties(${TARGET} PROPERTIES
        OUTPUT_NAME "${TARGET}${suffix}"
        LIBRARY_OUTPUT_DIRECTORY "${out_dir}"
        RUNTIME_OUTPUT_DIRECTORY "${out_dir}"
    )
endfunction()
