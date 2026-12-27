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

    # Data structures
    test_hash_set.cpp

    # Simulation tests
    test_metrics_manager.cpp
    test_simulation_manager.cpp
    test_working_set_tracker.cpp

    # Trace parsing
    test_trace_parser.cpp
    
    # API integration tests
    test_api_analytics.cpp

    # Compile actual Crow route implementations
    ../src/api/routes.cpp
)

# Link production logic, Crow and Catch2.
target_link_libraries(cachescope_tests
    PRIVATE
        cachescope_core
        Crow::Crow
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

