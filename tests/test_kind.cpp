#include <catch2/catch_amalgamated.hpp>

#include "cache/configuration/cache_kind.hpp"

TEST_CASE("Cache Kind Parsing", "[cache]") {
    SECTION("Valid cache kinds") {
        REQUIRE(parseCacheKind("direct") == CacheKind::Direct);
        REQUIRE(parseCacheKind("full") == CacheKind::Full);
        REQUIRE(parseCacheKind("2way") == CacheKind::TwoWay);
        REQUIRE(parseCacheKind("4way") == CacheKind::FourWay);
        REQUIRE(parseCacheKind("8way") == CacheKind::EightWay);
    }

    SECTION("Invalid cache kind") {
        REQUIRE_THROWS(parseCacheKind("invalid"));
        REQUIRE_THROWS(parseCacheKind("3way"));
        REQUIRE_THROWS(parseCacheKind(""));
    }
}