# CMakeLists.txt

# --------------------------------------------------
# CACHESCOPE AUTOMATED TESTS
# --------------------------------------------------

# Create the test executable.
add_executable(cachescope_tests

    test_cache_line.cpp

)

# Link the test executable against:
# 1. CacheScope production logic.
# 2. Catch2's implementation and provided main().
target_link_libraries(cachescope_tests
    PRIVATE
        cachescope_core
        Catch2::Catch2WithMain
)

target_compile_features(cachescope_tests
    PRIVATE
        cxx_std_17
)

# Discover Catch2 test cases and register them with CTest.
# PRE_TEST is useful for macOS environments and avoids
# requiring executable discovery immediately after linking.
catch_discover_tests(cachescope_tests
    DISCOVERY_MODE PRE_TEST
)

