// backend/tests/test_api_analytics.cpp
// These tests exercise the real registered Crow routes,
// not private helper functions.

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "api/routes.h"

#include <cstdint>
#include <string>
#include <utility>

// --------------------------------------------------
// TEST FIXTURE
// --------------------------------------------------

namespace {

class AnalyticsApiFixture {
public:
    crow::SimpleApp app;
    SimulationManager simulation;

    AnalyticsApiFixture() {
        registerRoutes(app, simulation);
        app.validate();
    }

    crow::response request(
        crow::HTTPMethod method,
        const std::string& url,
        const std::string& body = ""
    ) {
        crow::request req;
        crow::response res;

        req.method = method;
        req.url = url;
        req.body = body;

        app.handle_full(req, res);

        return res;
    }

    void configureSimulation() {
        const auto response = request(
            crow::HTTPMethod::Post,
            "/api/configure",
            R"({
                "cacheSize": 1024,
                "associativity": 2,
                "blockSize": 16,
                "policy": "LRU"
            })"
        );

        REQUIRE(response.code == 200);
    }

    void access(
        const std::string& address,
        const std::string& operation = "READ"
    ) {
        const std::string body =
            "{\"address\":\"" + address +
            "\",\"operation\":\"" + operation + "\"}";

        const auto response = request(
            crow::HTTPMethod::Post,
            "/api/access",
            body
        );

        REQUIRE(response.code == 200);
    }

    crow::json::rvalue getAnalytics() {
        const auto response = request(
            crow::HTTPMethod::Get,
            "/api/analytics/working-set"
        );

        REQUIRE(response.code == 200);

        auto json = crow::json::load(response.body);

        REQUIRE(static_cast<bool>(json));
        REQUIRE(json["success"].b());

        return json;
    }
};

} // namespace

// --------------------------------------------------
// CONFIGURATION TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics reject requests before configuration",
    "[api][analytics][working_set]"
) {
    AnalyticsApiFixture fixture;

    const auto response = fixture.request(
        crow::HTTPMethod::Get,
        "/api/analytics/working-set"
    );

    REQUIRE(response.code == 409);

    auto json = crow::json::load(response.body);

    REQUIRE(static_cast<bool>(json));
    REQUIRE_FALSE(json["success"].b());
    REQUIRE(json.has("error"));
}


// --------------------------------------------------
// EMPTY SIMULATION TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics return zero statistics after configuration",
    "[api][analytics][working_set]"
) {
    AnalyticsApiFixture fixture;

    fixture.configureSimulation();

    auto json = fixture.getAnalytics();

    const auto& workingSet =
        json["analytics"]["workingSet"];

    const auto& compulsoryMisses =
        json["analytics"]["compulsoryMisses"];

    const auto& hashSet =
        json["analytics"]["hashSet"];

    REQUIRE(workingSet["totalAccesses"].d() == 0.0);
    REQUIRE(workingSet["uniqueBlocks"].d() == 0.0);
    REQUIRE(workingSet["repeatedAccesses"].d() == 0.0);
    REQUIRE(workingSet["uniqueToTotalRatio"].d() == 0.0);

    REQUIRE(compulsoryMisses["count"].d() == 0.0);
    REQUIRE(compulsoryMisses["rate"].d() == 0.0);

    REQUIRE(hashSet["capacity"].d() == 16.0);
    REQUIRE(hashSet["loadFactor"].d() == 0.0);
    REQUIRE(hashSet["maximumProbeDistance"].d() == 0.0);
}


// --------------------------------------------------
// WORKING-SET TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics count unique and repeated blocks",
    "[api][analytics][working_set]"
) {
    AnalyticsApiFixture fixture;

    fixture.configureSimulation();

    // Block size = 16 bytes.
    //
    // 0x00 and 0x04 belong to block 0.
    // 0x10 belongs to block 1.
    // 0x20 belongs to block 2.

    fixture.access("0x0");
    fixture.access("0x4");
    fixture.access("0x10");
    fixture.access("0x20");

    auto json = fixture.getAnalytics();

    const auto& workingSet =
        json["analytics"]["workingSet"];

    REQUIRE(workingSet["totalAccesses"].d() == 4.0);
    REQUIRE(workingSet["uniqueBlocks"].d() == 3.0);
    REQUIRE(workingSet["repeatedAccesses"].d() == 1.0);

    REQUIRE(
        workingSet["uniqueToTotalRatio"].d() ==
        Catch::Approx(0.75)
    );
}


// --------------------------------------------------
// COMPULSORY-MISS TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics report compulsory misses correctly",
    "[api][analytics][compulsory_misses]"
) {
    AnalyticsApiFixture fixture;

    fixture.configureSimulation();

    fixture.access("0x0");
    fixture.access("0x4");
    fixture.access("0x10");
    fixture.access("0x20");

    auto json = fixture.getAnalytics();

    const auto& compulsoryMisses =
        json["analytics"]["compulsoryMisses"];

    // Three distinct memory blocks were accessed.
    REQUIRE(compulsoryMisses["count"].d() == 3.0);

    // Three compulsory misses out of four accesses.
    REQUIRE(
        compulsoryMisses["rate"].d() ==
        Catch::Approx(0.75)
    );
}


// --------------------------------------------------
// HASHSET DIAGNOSTIC TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics expose HashSet diagnostics",
    "[api][analytics][hash_set]"
) {
    AnalyticsApiFixture fixture;

    fixture.configureSimulation();

    fixture.access("0x0");
    fixture.access("0x10");
    fixture.access("0x20");

    auto json = fixture.getAnalytics();

    const auto& hashSet =
        json["analytics"]["hashSet"];

    REQUIRE(hashSet.has("capacity"));
    REQUIRE(hashSet.has("loadFactor"));
    REQUIRE(hashSet.has("maximumProbeDistance"));

    const double capacity =
        hashSet["capacity"].d();

    const double loadFactor =
        hashSet["loadFactor"].d();

    const double maximumProbeDistance =
        hashSet["maximumProbeDistance"].d();

    REQUIRE(capacity >= 16.0);
    REQUIRE(loadFactor == Catch::Approx(3.0 / capacity));
    REQUIRE(maximumProbeDistance >= 0.0);
}


// --------------------------------------------------
// RESET TESTS
// --------------------------------------------------

TEST_CASE(
    "Working-set analytics reset with the simulation",
    "[api][analytics][reset]"
) {
    AnalyticsApiFixture fixture;

    fixture.configureSimulation();

    fixture.access("0x0");
    fixture.access("0x4");
    fixture.access("0x10");

    // Confirm that analytics contain recorded accesses.
    auto beforeReset = fixture.getAnalytics();

    REQUIRE(
        beforeReset["analytics"]["workingSet"]
            ["totalAccesses"].d() == 3.0
    );

    // Reset through the actual HTTP endpoint.
    const auto resetResponse = fixture.request(
        crow::HTTPMethod::Post,
        "/api/reset"
    );

    REQUIRE(resetResponse.code == 200);

    // Retrieve analytics again through HTTP.
    auto afterReset = fixture.getAnalytics();

    const auto& workingSet =
        afterReset["analytics"]["workingSet"];

    const auto& compulsoryMisses =
        afterReset["analytics"]["compulsoryMisses"];

    const auto& hashSet =
        afterReset["analytics"]["hashSet"];

    REQUIRE(workingSet["totalAccesses"].d() == 0.0);
    REQUIRE(workingSet["uniqueBlocks"].d() == 0.0);
    REQUIRE(workingSet["repeatedAccesses"].d() == 0.0);
    REQUIRE(workingSet["uniqueToTotalRatio"].d() == 0.0);

    REQUIRE(compulsoryMisses["count"].d() == 0.0);
    REQUIRE(compulsoryMisses["rate"].d() == 0.0);

    // Reset clears entries but preserves allocated capacity.
    REQUIRE(hashSet["capacity"].d() == 16.0);
    REQUIRE(hashSet["loadFactor"].d() == 0.0);
    REQUIRE(hashSet["maximumProbeDistance"].d() == 0.0);
}


// --------------------------------------------------
// API DISCOVERY TESTS
// --------------------------------------------------

TEST_CASE(
    "Root endpoint advertises working-set analytics",
    "[api][analytics][discovery]"
) {
    AnalyticsApiFixture fixture;

    const auto response = fixture.request(
        crow::HTTPMethod::Get,
        "/"
    );

    REQUIRE(response.code == 200);

    auto json = crow::json::load(response.body);

    REQUIRE(static_cast<bool>(json));
    REQUIRE(json["success"].b());

    REQUIRE(
        json["endpoints"]["workingSetAnalytics"].s() ==
        "/api/analytics/working-set"
    );
}

