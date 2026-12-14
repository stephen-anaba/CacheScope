// main.cpp: This is the Application entry point
// The server is available at `http://localhost:18080`

#include "api/routes.h"
#include "simulation/simulation_manager.h"
#include "crow.h"
#include <exception>
#include <iostream>

int main() {
    try {
        // Create the simulation manager.
        // It remains alive throughout the server's lifetime.
        SimulationManager simulation;

        // Create the Crow HTTP application.
        crow::SimpleApp app;

        // Register all CacheScope API endpoints.
        registerRoutes(app, simulation);

        // Start the HTTP server.
        std::cout << "====================================\n";
        std::cout << "       CacheScope Backend\n";
        std::cout << "====================================\n";
        std::cout << "Server starting on port 18080...\n";

        app.port(18080)
           .multithreaded()
           .run();
    }
    catch (const std::exception& error) {
        std::cerr
            << "Fatal server error: "
            << error.what()
            << '\n';

        return 1;
    }

    return 0;
}

