// main.cpp: This is the Application entry point
// The server is available at `http://localhost:18080`.
// Creates the Crow application.
// Creates one SimulationManager.
// Creates a shared mutex.
// Registers the API routes.
// Reads server settings from environment variables.
// Starts Crow in multithreaded mode.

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

        // Bind to all network interfaces. 
        // This is important for containerized execution because
        // binding only to localhost inside a container can prevent
        // connections arriving through the published container port.
        app.bindaddr("0.0.0.0")
          .port(18080)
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

