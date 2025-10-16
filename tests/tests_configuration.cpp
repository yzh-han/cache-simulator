#include <catch2/catch_amalgamated.hpp>
#include "cache/configuration/configuration.hpp"
#include "cache/configuration/cache_kind.hpp"

TEST_CASE("Direct Mapped Cache Configuration", "[cache][configuration]") {
    Configuration config("L1", 32768, 64, "direct", "lru");
    
    SECTION("Basic properties are set correctly") {
        REQUIRE(config.name == "L1");
        REQUIRE(config.size == 32768);
        REQUIRE(config.lineSize == 64);
        REQUIRE(config.kind == CacheKind::Direct);
        REQUIRE(config.policy == ReplacementPolicy::LRU);
    }
    
    SECTION("Derived values are calculated correctly") {
        REQUIRE(config.lineNum == 512);
        REQUIRE(config.setNum == 512);
        REQUIRE(config.setSize == 1);
    }
    
    SECTION("Address bits are calculated correctly") {
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 9);
        REQUIRE(config.tagBits == 49);
    }
}

TEST_CASE("Set Associative Cache Configurations", "[cache][configuration]") {
    SECTION("2-way set associative") {
        Configuration config("L1", 32768, 64, "2way", "rr");
        
        REQUIRE(config.lineNum == 512);
        REQUIRE(config.setNum == 256);
        REQUIRE(config.setSize == 2);
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 8);
        REQUIRE(config.tagBits == 50);
    }
    
    SECTION("4-way set associative") {
        Configuration config("L1", 32768, 64, "4way", "lfu");
        
        REQUIRE(config.lineNum == 512);
        REQUIRE(config.setNum == 128);
        REQUIRE(config.setSize == 4);
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 7);
        REQUIRE(config.tagBits == 51);
    }
    
    SECTION("8-way set associative") {
        Configuration config("L1", 32768, 64, "8way", "lru");
        
        REQUIRE(config.lineNum == 512);
        REQUIRE(config.setNum == 64);
        REQUIRE(config.setSize == 8);
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 6);
        REQUIRE(config.tagBits == 52);
    }
}

TEST_CASE("Fully Associative Cache Configuration", "[cache][configuration]") {
    Configuration config("L1", 32768, 64, "full", "lru");
    
    SECTION("Basic and derived properties") {
        REQUIRE(config.lineNum == 512);
        REQUIRE(config.setNum == 1);
        REQUIRE(config.setSize == 512);
    }
    
    SECTION("Address bits") {
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 0);
        REQUIRE(config.tagBits == 58);
    }
}

TEST_CASE("Cache Configuration Validation", "[cache][configuration][validation]") {
    SECTION("Cache size must be power of 2") {
        REQUIRE_THROWS(
            Configuration("L1", 30000, 64, "direct", "lru")
        );
    }
    
    SECTION("Line size must be power of 2") {
        REQUIRE_THROWS(
            Configuration("L1", 32768, 100, "direct", "lru")
        );
    }
    
    SECTION("Cache size must be larger than line size") {
        REQUIRE_THROWS(
            Configuration("L1", 32, 64, "direct", "lru")
        );
    }
    
    SECTION("Line size cannot be zero") {
        REQUIRE_THROWS(
            Configuration("L1", 32768, 0, "direct", "lru")
        );
    }
}

TEST_CASE("Set Associative Cache Line Requirements", "[cache][configuration][validation]") {
    SECTION("2-way cache requires even number of lines") {
        REQUIRE_THROWS(
            Configuration("L1", 64, 64, "2way", "lru")
        );
    }
    
    SECTION("4-way cache requires lines divisible by 4") {
        REQUIRE_THROWS(
            Configuration("L1", 128, 64, "4way", "lru")
        );
    }
    
    SECTION("8-way cache requires lines divisible by 8") {
        REQUIRE_THROWS(
            Configuration("L1", 256, 64, "8way", "lru")
        );
    }
}

TEST_CASE("Edge Cases", "[cache][configuration][edge]") {
    SECTION("Minimum valid direct mapped configuration") {
        Configuration config("L1", 64, 64, "direct", "");
        REQUIRE(config.lineNum == 1);
        REQUIRE(config.setNum == 1);
        REQUIRE(config.indexBits == 0);
        REQUIRE(config.policy == ReplacementPolicy::NONE);
    }
    
    SECTION("Large cache configuration") {
        Configuration config("L3", 1073741824, 64, "8way", "lru"); // 1GB cache
        REQUIRE(config.lineNum == 16777216);
        REQUIRE(config.setNum == 2097152);
        REQUIRE(config.setSize == 8);
        REQUIRE(config.offsetBits == 6);
        REQUIRE(config.indexBits == 21);
        REQUIRE(config.tagBits == 37);
    }
    
    SECTION("All replacement policies with fully associative cache") {
        REQUIRE_NOTHROW(Configuration("L1", 32768, 64, "full", "lru"));
        REQUIRE_NOTHROW(Configuration("L1", 32768, 64, "full", "lfu"));
        REQUIRE_NOTHROW(Configuration("L1", 32768, 64, "full", "rr"));
        REQUIRE_NOTHROW(Configuration("L1", 32768, 64, "full", ""));
    }
}