
# This CMakeLists.txt preserves the executable name and run command.

# --------------------------------------------------
# CACHESCOPE CORE LIBRARY
# --------------------------------------------------
# Production logic shared by the backend and automated tests.
add_library(cachescope_core STATIC

    # Controllers
    src/application/configuration_controller.cpp
    src/application/address_processing_controller.cpp
    src/application/cache_resolution_controller.cpp

    # Cache domain
    src/cache/cache.cpp
    src/cache/cache_set.cpp

    # Data structures
    src/data_structures/hash_set.cpp

    # Simulation
    src/simulation/simulation_manager.cpp
    src/simulation/metrics_manager.cpp
    src/simulation/working_set_tracker.cpp

    # Trace parsing
    src/utils/trace_parser.cpp
)

# Expose backend headers to consumers of the core library.
target_include_directories(cachescope_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Configure C++17 and threading support.
target_compile_features(cachescope_core
    PUBLIC
        cxx_std_17
)

target_link_libraries(cachescope_core
    PUBLIC
        Threads::Threads
)

# --------------------------------------------------
# CACHESCOPE BACKEND EXECUTABLE
# --------------------------------------------------
add_executable(cachescope_backend

    # Application entry point
    src/main.cpp

    # Crow HTTP routes
    src/api/routes.cpp
)

target_link_libraries(cachescope_backend
    PRIVATE
        cachescope_core
        Crow::Crow
        Threads::Threads
)

target_compile_features(cachescope_backend
    PRIVATE
        cxx_std_17
)


# --------------------------------------------------
# HASH BENCHMARKS
# --------------------------------------------------
option(BUILD_HASH_BENCHMARKS
    "Build hash-related benchmarks"
    ON
)

if(BUILD_HASH_BENCHMARKS)

    # Analyse fingerprint and bucket distribution.
    add_executable(fingerprint_distribution
        benchmarks/fingerprint_distribution.cpp
    )

    target_compile_features(fingerprint_distribution
        PRIVATE
            cxx_std_17
    )

    # Benchmark actual HashSet operations and
    # analyse Robin Hood probe distances.
    add_executable(hash_set_performance
        benchmarks/hash_set_performance.cpp
    )

    target_link_libraries(hash_set_performance
        PRIVATE
            cachescope_core
    )

    target_compile_features(hash_set_performance
        PRIVATE
            cxx_std_17
    )

endif()

# --------------------------------------------------
# AUTOMATED TESTS
# --------------------------------------------------
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

