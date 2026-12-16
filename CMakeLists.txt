
cmake_minimum_required(VERSION 3.20)

project(CacheScope
    VERSION 1.0.0
    DESCRIPTION "Cache Memory Simulation System"
    LANGUAGES CXX
)

# Use modern C++.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable compiler warnings.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Required threading support.
find_package(Threads REQUIRED)

# Download and configure Crow 1.3.5.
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

# Build the backend.
add_subdirectory(backend)

