# SPDX-License-Identifier: GPL-2.0-or-later
#
# Normally driven by build.sh, which also packages the result as a .deb.
# Building by hand:
#   cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr -DEXPECTED_KWIN_VERSION=6.6.7
#   cmake --build build && ctest --test-dir build --output-on-failure

cmake_minimum_required(VERSION 3.22)

project(kwin_touchpad_filter VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# The version is required, not decorative: without one, ECM assumes a Qt 5
# project (wrong plugin install path) and KDECMakeSettings leaves
# CMAKE_LIBRARY_OUTPUT_DIRECTORY unset, which kcoreaddons_add_plugin rejects.
find_package(ECM 6.0 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
include(KDECMakeSettings)

# Widgets is for KWin, not for us: KWin::kwin lists Qt6::Widgets among its
# public link dependencies, but KWinConfig.cmake never looks it up.
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Test)
find_package(KF6 REQUIRED COMPONENTS CoreAddons)
find_package(KWin REQUIRED)

# Guard against building for a different KWin than the one installed.
# build.sh passes the upstream version of the installed libkwin6 package.
if(DEFINED EXPECTED_KWIN_VERSION AND NOT KWin_VERSION VERSION_EQUAL EXPECTED_KWIN_VERSION)
    message(FATAL_ERROR
        "KWin development files are version ${KWin_VERSION}, but the installed "
        "KWin is ${EXPECTED_KWIN_VERSION}. Finish the system upgrade first.")
endif()
message(STATUS "Building against KWin ${KWin_VERSION}")

option(KTF_BUILD_TESTS "Build the unit tests" ON)

# KWIN_EFFECT_FACTORY expands to a Q_OBJECT class carrying the plugin metadata.
# Tell AutoMoc so it doesn't warn that main.cpp has nothing for moc to do.
list(APPEND CMAKE_AUTOMOC_MACRO_NAMES KWIN_EFFECT_FACTORY)

# kcoreaddons_add_plugin is what KWin itself uses for effects. It installs to
# <Qt plugin dir>/kwin/effects/plugins, where KWin's PluginEffectLoader looks.
kcoreaddons_add_plugin(kwin_touchpad_filter
    SOURCES
        src/main.cpp
        src/effect.cpp
        src/swipefilter.cpp
        src/logging.cpp
    INSTALL_NAMESPACE "kwin/effects/plugins"
)
target_compile_definitions(kwin_touchpad_filter PRIVATE
    KTF_KWIN_BUILD_VERSION="${KWin_VERSION}"
)
target_compile_options(kwin_touchpad_filter PRIVATE -Wall -Wextra)
target_link_libraries(kwin_touchpad_filter PRIVATE
    KWin::kwin
    KF6::CoreAddons
    Qt6::Core
)
# Fail at link time, not inside KWin, if a symbol is missing.
target_link_options(kwin_touchpad_filter PRIVATE -Wl,--no-undefined)

if(KTF_BUILD_TESTS)
    enable_testing()
    # The state machine has no KWin dependency, so its tests link only QtTest.
    add_executable(test_swipesuppressor tests/test_swipesuppressor.cpp)
    target_include_directories(test_swipesuppressor PRIVATE src)
    target_compile_options(test_swipesuppressor PRIVATE -Wall -Wextra)
    target_link_libraries(test_swipesuppressor PRIVATE Qt6::Test)
    add_test(NAME swipesuppressor COMMAND test_swipesuppressor)
endif()
