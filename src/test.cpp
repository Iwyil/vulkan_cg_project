#include <catch2/catch_test_macros.hpp>

TEST_CASE("Test (should fail)", "[test]") { REQUIRE(false); }

TEST_CASE("Test (should pass)", "[test]") { REQUIRE(true); }
