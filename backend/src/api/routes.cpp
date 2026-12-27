/* This implementation provides thread-safe access to SimulationManager.
*/

#include "routes.h"

#include "../utils/trace_parser.h"
#include "crow.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>

// --------------------------------------------------
// JSON RESPONSE HELPERS
// --------------------------------------------------

namespace {

// Creates a JSON HTTP response.
crow::response jsonResponse(int status, crow::json::wvalue body) {
  crow::response response;

  response.code = status;
  response.set_header("Content-Type", "application/json");

  response.body = body.dump();

  return response;
}

// Creates a standardized error response.
crow::response errorResponse(int status, const std::string &message) {
  crow::json::wvalue body;

  body["success"] = false;
  body["error"] = message;

  return jsonResponse(status, std::move(body));
}

// Converts an access result into JSON.
crow::json::wvalue accessToJson(const CacheAccessResult &result) {
  crow::json::wvalue json;

  json["hit"] = result.hit;
  json["eviction"] = result.eviction;
  json["dirtyEviction"] = result.dirtyEviction;

  json["address"] = result.address;
  json["tag"] = result.tag;
  json["setIndex"] = result.setIndex;
  json["blockOffset"] = result.blockOffset;
  json["way"] = result.way;

  return json;
}

// Converts the metrics structure into JSON.
crow::json::wvalue metricsToJson(const Metrics &metrics) {
  crow::json::wvalue json;

  json["totalAccesses"] = metrics.totalAccesses;
  json["hits"] = metrics.hits;
  json["misses"] = metrics.misses;
  json["evictions"] = metrics.evictions;
  json["dirtyEvictions"] = metrics.dirtyEvictions;

  json["hitRate"] = metrics.hitRate;
  json["missRate"] = metrics.missRate;

  return json;
}

// Creates a complete snapshot of the current cache.
crow::json::wvalue cacheToJson(const Cache &cache) {
  crow::json::wvalue json;

  const auto &sets = cache.getSets();

  json["numberOfSets"] = sets.size();
  json["blockSize"] = cache.getAddressMapper().getBlockSize();

  json["associativity"] = sets.empty() ? 0 : sets.front().getLines().size();

  json["replacementPolicy"] = cache.getReplacementPolicy().name();

  crow::json::wvalue::list setList;

  // Iterate through every cache set.
  for (size_t setIndex = 0; setIndex < sets.size(); ++setIndex) {

    const CacheSet &set = sets[setIndex];

    crow::json::wvalue setJson;

    setJson["index"] = setIndex;

    crow::json::wvalue::list lineList;

    // Iterate through every cache line.
    for (size_t way = 0; way < set.getLines().size(); ++way) {

      const CacheLine &line = set.getLines()[way];

      crow::json::wvalue lineJson;

      lineJson["way"] = way;
      lineJson["tag"] = line.getTag();

      lineJson["valid"] = line.isValid();
      lineJson["dirty"] = line.isDirty();

      lineJson["lastAccessTime"] = line.getLastAccessTime();

      lineJson["insertionTime"] = line.getInsertionTime();

      lineList.emplace_back(std::move(lineJson));
    }

    setJson["lines"] = std::move(lineList);

    setList.emplace_back(std::move(setJson));
  }

  json["sets"] = std::move(setList);

  return json;
}

// Ensures that a JSON request contains an object.
bool isJsonObject(const crow::json::rvalue &body) {
  return body.t() == crow::json::type::Object;
}

// Retrieves a required string field.
std::string requiredString(const crow::json::rvalue &body,
                           const std::string &key) {
  if (!body.has(key) || body[key].t() != crow::json::type::String) {

    throw std::invalid_argument("Missing or invalid string field: " + key);
  }

  return body[key].s();
}

// Retrieves a required unsigned integer from a JSON object.
//
// Rejects:
// - Missing fields.
// - Non-numeric fields.
// - Negative numbers.
// - Fractional numbers.
// - Values exceeding uint64_t.
uint64_t requiredUnsigned(const crow::json::rvalue &body,
                          const std::string &key) {
  if (!body.has(key)) {
    throw std::invalid_argument("Missing required numeric field: " + key);
  }

  const auto &field = body[key];

  if (field.t() != crow::json::type::Number) {
    throw std::invalid_argument("Field must be an unsigned integer: " + key);
  }

  // Crow's JSON numeric accessor provides a floating-point value.
  // Validate its range and integrality before conversion.
  const double value = field.d();

  if (!std::isfinite(value) || value < 0.0 || std::floor(value) != value ||
      static_cast<long double>(value) >
          static_cast<long double>(std::numeric_limits<uint64_t>::max())) {

    throw std::invalid_argument("Field must be a non-negative integer: " + key);
  }

  return static_cast<uint64_t>(value);
} // end of requiredUnsigned()

// Normalizes policy names.
std::string normalizePolicy(std::string policy) {
  std::transform(policy.begin(), policy.end(), policy.begin(),
                 [](unsigned char character) {
                   return static_cast<char>(std::toupper(character));
                 });

  return policy;
}

} // namespace

// --------------------------------------------------
// ROUTE REGISTRATION
// --------------------------------------------------

void registerRoutes(crow::SimpleApp &app, SimulationManager &simulation) {
  // All requests that access the simulation share this mutex.
  // This protects the mutable simulation state from concurrent
  // HTTP requests.
  auto simulationMutex = std::make_shared<std::mutex>(); 
<<<<<<< HEAD

  // Provides a simple landing endpoint for developers.
  // This makes http://localhost:18080 useful in a browser
  // instead of returning Crow's default 404 response.
=======
>>>>>>> 0fd74f0 (minor modifications)

  // --------------------------------------------------
  // GET /
  // --------------------------------------------------
  // Provides a simple landing endpoint so opening the server
  // address in a browser does not produce an unexplained 404.
  // This is the root endpoint
  CROW_ROUTE(app, "/")
  ([]() {
    crow::json::wvalue response;

    response["success"] = true;
    response["application"] = "CacheScope";
    response["description"] = "Cache Memory Simulation and Visualization API";
    response["version"] = "1.0.0";
    response["message"] = "The CacheScope backend is running.";

    response["endpoints"]["health"] = "/api/health";
    response["endpoints"]["status"] = "/api/status";
    response["endpoints"]["configure"] = "/api/configure";
    response["endpoints"]["access"] = "/api/access";
    response["endpoints"]["trace"] = "/api/trace";
    response["endpoints"]["cache"] = "/api/cache";
    response["endpoints"]["metrics"] = "/api/metrics";
    response["endpoints"]["reset"] = "/api/reset";
    response["endpoints"]["workingSetAnalytics"] =
    "/api/analytics/working-set"; 

    return jsonResponse(200, std::move(response));
  });

  // --------------------------------------------------
  // GET /api/health
  // --------------------------------------------------

  // Reports whether the HTTP application is responding.
  // This endpoint deliberately does not require cache configuration.
  CROW_ROUTE(app, "/api/health")
  ([]() {
    crow::json::wvalue response;

    response["success"] = true;
    response["status"] = "healthy";
    response["application"] = "CacheScope";

    return jsonResponse(200, std::move(response));
  });

// --------------------------------------------------
// GET /api/analytics/working-set
// --------------------------------------------------
// uses the existing simulation mutex, rejects requests before
// configuration, returns working-set stats, returns 
// compulsory-miss stats, returns custom HashSet diagnostics, 
// handes empty simulations without division by zero, does not 
// modify simulation state 
CROW_ROUTE(app, "/api/analytics/working-set")
([&simulation, simulationMutex]() {

    std::lock_guard<std::mutex> lock(*simulationMutex);

    try {

        // Working-set analytics require a configured simulation.
        if (!simulation.isConfigured()) {

            return errorResponse(
                409,
                "Cache has not been configured."
            );
        }

        const WorkingSetStatistics& statistics =
            simulation.getWorkingSetStatistics();

        // Calculate the unique-to-total access ratio.
        const double uniqueToTotalRatio =
            statistics.totalAccesses == 0
                ? 0.0
                : static_cast<double>(statistics.uniqueBlocks) /
                  static_cast<double>(statistics.totalAccesses);

        crow::json::wvalue response;

        response["success"] = true;

        // Working-set analytics.
        response["analytics"]["workingSet"]["totalAccesses"] =
            statistics.totalAccesses;

        response["analytics"]["workingSet"]["uniqueBlocks"] =
            statistics.uniqueBlocks;

        response["analytics"]["workingSet"]["repeatedAccesses"] =
            statistics.repeatedAccesses;

        response["analytics"]["workingSet"]["uniqueToTotalRatio"] =
            uniqueToTotalRatio;

        // Compulsory-miss analytics.
        response["analytics"]["compulsoryMisses"]["count"] =
            statistics.compulsoryMisses;

        response["analytics"]["compulsoryMisses"]["rate"] =
            statistics.compulsoryMissRate;

        // Underlying HashSet diagnostics.
        response["analytics"]["hashSet"]["capacity"] =
            simulation.getWorkingSetHashSetCapacity();

        response["analytics"]["hashSet"]["loadFactor"] =
            simulation.getWorkingSetHashSetLoadFactor();

        response["analytics"]["hashSet"]["maximumProbeDistance"] =
            simulation.getWorkingSetMaximumProbeDistance();

        return jsonResponse(200, std::move(response));

    } catch (const std::logic_error& error) {

        return errorResponse(409, error.what());

    } catch (const std::exception& error) {

        return errorResponse(500, error.what());
    }
});

  // --------------------------------------------------
  // POST /api/configure
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/configure")
      .methods(crow::HTTPMethod::Post)(
          [&simulation, simulationMutex](const crow::request &request) {
            std::lock_guard<std::mutex> lock(*simulationMutex);

            try {
              auto body = crow::json::load(request.body);

              if (!body || !isJsonObject(body)) {
                return errorResponse(400, "Invalid JSON request.");
              }

              const uint64_t cacheSize = requiredUnsigned(body, "cacheSize");

              const uint64_t associativity =
                  requiredUnsigned(body, "associativity");

              const uint64_t blockSize = requiredUnsigned(body, "blockSize");

              const std::string policy =
                  normalizePolicy(requiredString(body, "policy"));

              // Configure the simulation.
              simulation.configure(cacheSize, associativity, blockSize, policy);

              crow::json::wvalue response;

              response["success"] = true;
              response["message"] = "Cache configured successfully.";

              response["configuration"]["cacheSize"] = cacheSize;

              response["configuration"]["associativity"] = associativity;

              response["configuration"]["blockSize"] = blockSize;

              response["configuration"]["policy"] = policy;

              return jsonResponse(200, std::move(response));
            } catch (const std::invalid_argument &error) {
              return errorResponse(400, error.what());
            } catch (const std::exception &error) {
              return errorResponse(500, error.what());
            }
          });

  // --------------------------------------------------
  // POST /api/access
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/access")
      .methods(crow::HTTPMethod::Post)(
          [&simulation, simulationMutex](const crow::request &request) {
            std::lock_guard<std::mutex> lock(*simulationMutex);

            try {
              auto body = crow::json::load(request.body);

              if (!body || !isJsonObject(body)) {
                return errorResponse(400, "Invalid JSON request.");
              }

              const std::string address = requiredString(body, "address");

              std::string operation =
                  normalizePolicy(requiredString(body, "operation"));

              MemoryOperation memoryOperation;

              if (operation == "READ") {
                memoryOperation = MemoryOperation::READ;
              } else if (operation == "WRITE") {
                memoryOperation = MemoryOperation::WRITE;
              } else {
                return errorResponse(400, "Operation must be READ or WRITE.");
              }

              // Process the requested memory access.
              const CacheAccessResult result =
                  simulation.submitAddress(address, memoryOperation);

              crow::json::wvalue response;

              response["success"] = true;
              response["result"] = accessToJson(result);

              response["metrics"] = metricsToJson(simulation.getMetrics());

              // Return the updated cache snapshot.
              response["cache"] = cacheToJson(simulation.getCache());

              return jsonResponse(200, std::move(response));
            } catch (const std::invalid_argument &error) {
              return errorResponse(400, error.what());
            } catch (const std::logic_error &error) {
              return errorResponse(409, error.what());
            } catch (const std::exception &error) {
              return errorResponse(500, error.what());
            }
          });

  // --------------------------------------------------
  // POST /api/trace
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/trace")
      .methods(crow::HTTPMethod::Post)(
          [&simulation, simulationMutex](const crow::request &request) {
            std::lock_guard<std::mutex> lock(*simulationMutex);

            try {
              auto body = crow::json::load(request.body);

              if (!body || !isJsonObject(body)) {
                return errorResponse(400, "Invalid JSON request.");
              }

              // Accept trace content directly instead of a server path.
              const std::string content = requiredString(body, "content");

              std::istringstream traceStream(content);

              // Parse the entire trace before executing any accesses.
              const auto entries = TraceParser::parse(traceStream);

              // Execute the parsed memory operations sequentially.
              const auto results = simulation.executeTrace(entries);

              crow::json::wvalue response;

              response["success"] = true;
              response["processedEntries"] = results.size();

              crow::json::wvalue::list resultList;

              for (const CacheAccessResult &result : results) {
                resultList.emplace_back(accessToJson(result));
              }

              response["results"] = std::move(resultList);

              response["metrics"] = metricsToJson(simulation.getMetrics());

              response["cache"] = cacheToJson(simulation.getCache());

              return jsonResponse(200, std::move(response));
            } catch (const TraceParseError &error) {
              crow::json::wvalue response;

              response["success"] = false;
              response["error"] = error.what();
              response["lineNumber"] = error.getLineNumber();

              return jsonResponse(400, std::move(response));
            } catch (const std::invalid_argument &error) {
              return errorResponse(400, error.what());
            } catch (const std::logic_error &error) {
              return errorResponse(409, error.what());
            } catch (const std::exception &error) {
              return errorResponse(500, error.what());
            }
          });

  // --------------------------------------------------
  // POST /api/reset
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/reset")
      .methods(crow::HTTPMethod::Post)(
          [&simulation, simulationMutex](const crow::request &) {
            std::lock_guard<std::mutex> lock(*simulationMutex);

            try {
              simulation.reset();

              crow::json::wvalue response;

              response["success"] = true;
              response["message"] = "Simulation reset successfully.";

              response["metrics"] = metricsToJson(simulation.getMetrics());

              response["cache"] = cacheToJson(simulation.getCache());

              return jsonResponse(200, std::move(response));
            } catch (const std::logic_error &error) {
              return errorResponse(409, error.what());
            } catch (const std::exception &error) {
              return errorResponse(500, error.what());
            }
          });

  // --------------------------------------------------
  // GET /api/metrics
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/metrics")
  ([&simulation, simulationMutex]() {
    std::lock_guard<std::mutex> lock(*simulationMutex);

    crow::json::wvalue response;

    response["success"] = true;

    response["metrics"] = metricsToJson(simulation.getMetrics());

    return jsonResponse(200, std::move(response));
  }); 

  // --------------------------------------------------
  // GET /api/cache/summary
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/cache/summary")
  ([&simulation, simulationMutex]() {
    // Protect the simulation while inspecting cache state.
    std::lock_guard<std::mutex> lock(*simulationMutex);

    try {

      // A cache must be configured before a summary
      // can be generated.
      if (!simulation.isConfigured()) {
        return errorResponse(409, "Cache has not been configured.");
      }

      const Cache &cache = simulation.getCache();

      const auto &sets = cache.getSets();

      crow::json::wvalue response;

      response["success"] = true;

      // Return the main cache configuration.
      response["cache"]["numberOfSets"] = sets.size();

      response["cache"]["blockSize"] = cache.getAddressMapper().getBlockSize();

      response["cache"]["associativity"] =
          sets.empty() ? 0 : sets.front().getLines().size();

      response["cache"]["replacementPolicy"] =
          cache.getReplacementPolicy().name();

      // Calculate aggregate cache-line statistics.
      uint64_t totalLines = 0;
      uint64_t validLines = 0;
      uint64_t dirtyLines = 0;

      for (const CacheSet &set : sets) {

        for (const CacheLine &line : set.getLines()) {

          ++totalLines;

          if (line.isValid()) {
            ++validLines;
          }

          if (line.isValid() && line.isDirty()) {
            ++dirtyLines;
          }
        }
      }

      // Return aggregate statistics rather than
      // serializing every individual cache line.
      response["cache"]["totalLines"] = totalLines;

      response["cache"]["validLines"] = validLines;

      response["cache"]["invalidLines"] = totalLines - validLines;

      response["cache"]["dirtyLines"] = dirtyLines;

      return jsonResponse(200, std::move(response));

    } catch (const std::exception &error) {

      return errorResponse(500, error.what());
    }
  });

  // --------------------------------------------------
  // GET /api/cache
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/cache")
  ([&simulation, simulationMutex]() {
    std::lock_guard<std::mutex> lock(*simulationMutex);

    try {
      if (!simulation.isConfigured()) {
        return errorResponse(409, "Cache has not been configured.");
      }

      crow::json::wvalue response;

      response["success"] = true;

      response["cache"] = cacheToJson(simulation.getCache());

      return jsonResponse(200, std::move(response));
    } catch (const std::exception &error) {
      return errorResponse(500, error.what());
    }
  });

  // --------------------------------------------------
  // GET /api/status
  // --------------------------------------------------

  CROW_ROUTE(app, "/api/status")
  ([&simulation, simulationMutex]() {
    std::lock_guard<std::mutex> lock(*simulationMutex);

    crow::json::wvalue response;

    response["success"] = true;
    response["configured"] = simulation.isConfigured();

    if (simulation.isConfigured()) {
      const auto &config = simulation.getConfiguration();

      response["configuration"]["cacheSize"] = config.cacheSize;

      response["configuration"]["associativity"] = config.associativity;

      response["configuration"]["blockSize"] = config.blockSize;

      response["configuration"]["policy"] = config.policy;
    }

    return jsonResponse(200, std::move(response));
  });
}
