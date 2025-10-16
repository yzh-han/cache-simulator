#include <catch2/catch_amalgamated.hpp>
#include "cache/configuration/replacement_policy.hpp"

TEST_CASE("Replacement Policy parsing and validation", "[cache][policy]") {
    SECTION("Valid replacement policies are parsed correctly") {
        REQUIRE(parseReplacementPolicy("rr") == ReplacementPolicy::RoundRobin);
        REQUIRE(parseReplacementPolicy("lru") == ReplacementPolicy::LRU);
        REQUIRE(parseReplacementPolicy("lfu") == ReplacementPolicy::LFU);
        REQUIRE(parseReplacementPolicy("") == ReplacementPolicy::NONE);
    }

    SECTION("Invalid replacement policies throw exceptions") {
        REQUIRE_THROWS(parseReplacementPolicy("invalid"));
        REQUIRE_THROWS(parseReplacementPolicy("fifo"));
        REQUIRE_THROWS(parseReplacementPolicy("random"));
    }
}