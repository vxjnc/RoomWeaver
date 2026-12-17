cmake_minimum_required(VERSION 3.28)

project(RoomWeaver VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
endif()

include(dependencies)

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
if(ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
else()
    message(STATUS "LTO disabled: ${ipo_error}")
endif()

# --- Core library ---
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(FILTER CORE_SOURCES EXCLUDE REGEX "src/godot/")
set(CORE_TARGET ${PROJECT_NAME}_core)
add_library(${CORE_TARGET} STATIC ${CORE_SOURCES})
set_property(TARGET ${CORE_TARGET} PROPERTY POSITION_INDEPENDENT_CODE ON)
target_include_directories(${CORE_TARGET} PUBLIC "${CMAKE_SOURCE_DIR}/src")

target_link_libraries(${CORE_TARGET} PUBLIC
    Clipper2
    boost_headers_only
    glm::glm
    magic_enum::magic_enum
    UTL::include
)

target_compile_definitions(${CORE_TARGET} PUBLIC
    GLM_ENABLE_EXPERIMENTAL
    UTL_ASSERTION_ENABLE_SHORTCUT
)

if(MSVC)
    target_compile_options(${CORE_TARGET} PUBLIC
        /W4
        /Zc:preprocessor
        /diagnostics:caret
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${CORE_TARGET} PUBLIC
        -Wall
        -Wextra
        -Wpedantic
        -fdiagnostics-color=always
        -fdiagnostics-show-template-tree
        -fno-elide-type
        -ftemplate-backtrace-limit=8
        -fconcepts-diagnostics-depth=3
        -fmax-errors=5
    )
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${CORE_TARGET} PUBLIC
        -Wall
        -Wextra
        -Wpedantic
        -fdiagnostics-color=always
        -fdiagnostics-show-template-tree
        -fno-elide-type
        -ftemplate-backtrace-limit=8
        -ferror-limit=5
    )
endif()

# --- GDExtension ---
include(gdextension)
file(GLOB_RECURSE GDEXTENSION_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/godot/*.cpp")
add_gdextension(${PROJECT_NAME}
    CORE    ${CORE_TARGET}
    SOURCES ${GDEXTENSION_SOURCES}
)

if(NOT "${CMAKE_BINARY_DIR}" STREQUAL "${CMAKE_SOURCE_DIR}/build")
    file(CREATE_LINK
        "${CMAKE_BINARY_DIR}/compile_commands.json"
        "${CMAKE_SOURCE_DIR}/build/compile_commands.json"
        SYMBOLIC
    )
endif()
