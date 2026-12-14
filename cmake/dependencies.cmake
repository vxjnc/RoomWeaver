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
    GITHUB_REPOSITORY godotengine/godot-cpp
    GIT_TAG 10.0.1-stable
    SYSTEM TRUE
    OPTIONS
        "GODOTCPP_API_VERSION 4.3"
        "GODOTCPP_BUILD_PROFILE ${CMAKE_SOURCE_DIR}/build_profile.json"
)
