# Preserves Crow configuration and adds Catch2 v3.16

cmake_minimum_required(VERSION 3.20)

project(CacheScope
    VERSION 1.0.0
    DESCRIPTION "Cache Memory Simulation System"
    LANGUAGES CXX
)

# --------------------------------------------------
# C++ CONFIGURATION
# --------------------------------------------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable useful compiler warnings.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Required threading support.
find_package(Threads REQUIRED)

# Enable CTest and expose BUILD_TESTING.
include(CTest)

# --------------------------------------------------
# CROW DEPENDENCY
# --------------------------------------------------

include(FetchContent)

set(CROW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CROW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CROW_BUILD_TOOLS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG v1.3.5
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(Crow)

# --------------------------------------------------
# CATCH2 TEST FRAMEWORK
# --------------------------------------------------

if(BUILD_TESTING)

    # Catch2's own tests are not required by CacheScope.
    set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(Catch2)

    # Make Catch2's CMake helper functions available.
    list(APPEND CMAKE_MODULE_PATH
        ${catch2_SOURCE_DIR}/extras
    )

    include(Catch)

endif()

# --------------------------------------------------
# CACHESCOPE BACKEND
# --------------------------------------------------

add_subdirectory(backend)

