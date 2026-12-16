// This header exposes one function for registering all API endpoints. The routes assume ConfigurationController recognizes "RANDOM" in addition to "LRU" and "FIFO"

#pragma once

#include "crow.h"
#include "../simulation/simulation_manager.h"

// Registers all CacheScope API endpoints.
//
// The SimulationManager is owned by main.cpp and remains alive
// for the lifetime of the Crow application.
void registerRoutes(
    crow::SimpleApp& app,
    SimulationManager& simulation
);

