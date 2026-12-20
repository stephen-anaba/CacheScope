# CMakeLists.txt

# --------------------------------------------------
# CACHESCOPE AUTOMATED TESTS
# --------------------------------------------------

# Build all CacheScope unit tests into one executable.
add_executable(cachescope_tests

    # Cache domain tests
    test_cache_line.cpp
    test_address_mapper.cpp
    test_cache_set.cpp
    test_cache.cpp
    test_replacement_policies.cpp
    test_trace_parser.cpp

    # Simulation tests
    test_metrics_manager.cpp
    test_simulation_manager.cpp

    # Utilities and data structures
    test_trace_parser.cpp
    test_hash_set.cpp

)

# Link production logic and Catch2's provided main().
# Catch2 remains a test-only dependency.
target_link_libraries(cachescope_tests
    PRIVATE
        cachescope_core
        Catch2::Catch2WithMain
)

target_compile_features(cachescope_tests
    PRIVATE
        cxx_std_17
)

# Automatically discover and register Catch2 test cases.
catch_discover_tests(cachescope_tests
    DISCOVERY_MODE PRE_TEST
)

