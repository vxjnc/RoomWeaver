if(DEFINED ENV{CPM_SOURCE_CACHE})
    set(_cpm_source_cache "$ENV{CPM_SOURCE_CACHE}")
else()
    set(_cpm_source_cache "${CMAKE_SOURCE_DIR}/.cache/cpm")
    set(CPM_SOURCE_CACHE "${_cpm_source_cache}" CACHE PATH "CPM source cache")
endif()

set(CPM_DOWNLOAD_VERSION 0.43.2)
set(CPM_DOWNLOAD_LOCATION "${_cpm_source_cache}/cmake/CPM_${CPM_DOWNLOAD_VERSION}.cmake")

if(NOT EXISTS ${CPM_DOWNLOAD_LOCATION})
    message(STATUS "Downloading CPM.cmake v${CPM_DOWNLOAD_VERSION}")
    file(DOWNLOAD
        https://github.com/cpm-cmake/CPM.cmake/releases/download/v${CPM_DOWNLOAD_VERSION}/CPM.cmake
        ${CPM_DOWNLOAD_LOCATION}
        STATUS download_status
    )
    list(GET download_status 0 status_code)
    if(NOT status_code EQUAL 0)
        list(GET download_status 1 status_message)
        file(REMOVE ${CPM_DOWNLOAD_LOCATION})
        message(FATAL_ERROR "Failed to download CPM.cmake: ${status_message}")
    endif()
endif()
include(${CPM_DOWNLOAD_LOCATION})

# --- Godot ---
CPMAddPackage(
    NAME godot-cpp
    URL https://github.com/godotengine/godot-cpp/archive/refs/tags/10.0.1-stable.zip
    SYSTEM TRUE
    OPTIONS
        "GODOTCPP_API_VERSION 4.3"
        "GODOTCPP_BUILD_PROFILE ${CMAKE_SOURCE_DIR}/build_profile.json"
)

# --- Clipper2 ---
CPMAddPackage(
    NAME Clipper2
    VERSION 3.0.0
    URL https://github.com/PolyClipping/Clipper2/archive/refs/tags/Clipper2_3.0.0.zip
    SYSTEM TRUE
    SOURCE_SUBDIR CPP
    OPTIONS
        "CLIPPER2_UTILS OFF"
        "CLIPPER2_EXAMPLES OFF"
        "CLIPPER2_TESTS OFF"
        "CLIPPER2_USINGZ OFF"
        "BUILD_SHARED_LIBS OFF"
)
if(MSVC)
    target_compile_options(Clipper2 PRIVATE /WX-)
else()
    target_compile_options(Clipper2 PRIVATE -Wno-error)
endif()

# --- Boost.Graph ---
CPMAddPackage(
    NAME Boost
    VERSION 1.92.0
    URL https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-cmake.zip
    DOWNLOAD_ONLY YES
)
file(GLOB _boost_includes
    "${Boost_SOURCE_DIR}/libs/*/include"
    "${Boost_SOURCE_DIR}/libs/numeric/*/include"
)
add_library(boost_headers_only INTERFACE)
target_include_directories(boost_headers_only SYSTEM INTERFACE ${_boost_includes})


# --- magic_enum ---
CPMAddPackage(
    NAME   magic_enum
    URL    https://github.com/Neargye/magic_enum/archive/refs/tags/v0.10.0.zip
    SYSTEM TRUE
)

# --- GLM ---
CPMAddPackage(
    NAME   GLM
    URL    https://github.com/g-truc/glm/releases/download/1.0.3/glm-1.0.3.zip
    SYSTEM TRUE
    OPTIONS
        "GLM_BUILD_LIBRARY OFF"
        "GLM_BUILD_TESTS OFF"
        "GLM_BUILD_INSTALL OFF"
        "GLM_ENABLE_CXX_20 ON"
)

# --- UTL ---
CPMAddPackage(
    NAME   UTL
    URL    https://github.com/DmitriBogdanov/UTL/archive/539522d56ad8f36701e709ea2fe97e05b9ca9083.zip
    SYSTEM TRUE
)
