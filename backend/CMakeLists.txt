
add_executable(cachescope_backend

    src/main.cpp

    # API
    src/api/routes.cpp

    # Controllers
    src/application/configuration_controller.cpp
    src/application/address_processing_controller.cpp
    src/application/cache_resolution_controller.cpp

    # Cache
    src/cache/cache.cpp
    src/cache/cache_set.cpp

    # Simulation
    src/simulation/simulation_manager.cpp
    src/simulation/metrics_manager.cpp

    # Utilities
    src/utils/trace_parser.cpp
)

target_include_directories(cachescope_backend
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(cachescope_backend
    PRIVATE
        Crow::Crow
        Threads::Threads
)

target_compile_features(cachescope_backend
    PRIVATE
        cxx_std_17
)

