#include <catch2/catch_amalgamated.hpp>
#include "utils/error.hpp"
#include <string>


void helperFunction() {
    THROW_RUNTIME_ERROR("Error in helper function");
}

TEST_CASE("Error handling and location reporting", "[error]") {
    SECTION("Direct throw in test case") {
        try {
            THROW_RUNTIME_ERROR("test error message");
            FAIL("Exception was not thrown as expected");
        }
        catch (const std::runtime_error& e) {
            std::string errorMsg = e.what();
            REQUIRE(errorMsg.find("test_error.cpp") != std::string::npos);
            REQUIRE(errorMsg.find("test error message") != std::string::npos);
        }
    }

    SECTION("Throw from helper function") {
        try {
            helperFunction();
            FAIL("Exception was not thrown as expected");
        }
        catch (const std::runtime_error& e) {
            std::string errorMsg = e.what();
            REQUIRE(errorMsg.find("test_error") != std::string::npos);
            REQUIRE(errorMsg.find("helperFunction") != std::string::npos);
            REQUIRE(errorMsg.find("Error in helper function") != std::string::npos);
        }
    }
}