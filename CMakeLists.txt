cmake_minimum_required(VERSION 4.3.0)
project(lumen C CXX)
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()
include("${PROJECT_SOURCE_DIR}/cmake/CMakeInit.cmake" REQUIRED)
metadata("lumen" 1 0 0 "alpha.1" "Cross-platform C ABI library for graphics and visual rendering.")
configure("${TARGET_VENDOR}" "${TARGET_SYSTEM}" "${TARGET_ARCHITECTURE}")
define("cmake/CMakeConfig.h" "cmakecfg.h")

# Reuse parent-provided Core targets, or select source or installed consumption.
option(CATALYST_LUMEN_USE_INSTALLED_CORE "Consume an installed catalyst-core package" OFF)
set(CATALYST_CORE_REVISION "v1.0.0-beta.6" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_LUMEN_USE_INSTALLED_CORE)
        find_package(catalyst-core 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        # An explicitly requested full Core installation needs every module.
        set(CORE_FETCH_OPTIONS EXCLUDE_FROM_ALL)
        if(CATALYST_CORE_INSTALL)
            set(CORE_FETCH_OPTIONS "")
        endif()
        FetchContent_Declare(
            catalyst-core
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
            ${CORE_FETCH_OPTIONS}
        )
        FetchContent_MakeAvailable(catalyst-core)
    endif()
endif()
if(NOT TARGET Catalyst::catalyst)
    message(FATAL_ERROR "Lumen requires the Core target Catalyst::catalyst.")
endif()

add_library(lumrdlib_shared SHARED)
add_library(lumrdlib_static STATIC)
add_library(Catalyst::lumrdlib_shared ALIAS lumrdlib_shared)
add_library(Catalyst::lumrdlib_static ALIAS lumrdlib_static)
configure_target(NAME lumrd TARGETS lumrdlib_shared lumrdlib_static SOURCES src/lumrdlib.cpp)
foreach(TARGET_NAME lumrdlib_shared lumrdlib_static)
    target_include_directories(${TARGET_NAME} PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst)
endforeach()
target_compile_definitions(lumrdlib_shared PRIVATE LUMRDLIB_EXPORTS INTERFACE LUMRDLIB_USE_DLL)
