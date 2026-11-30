#include "catch/catch_amalgamated.hpp"
#include "CampusCompass.h"

#include <sstream>

using namespace std;

TEST_CASE("Five incorrect commands") {
    CampusCompass compass;
    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
    ostringstream out;

    CHECK_FALSE(compass.ParseCommand("instert \"Amy\" 12345678 1 1 COP3502", out));
    CHECK_FALSE(compass.ParseCommand("insert \"A11y\" 12345678 1 1 COP3502", out));
    CHECK_FALSE(compass.ParseCommand("insert \"Amy\" 1234567 1 1 COP3502", out));
    CHECK_FALSE(compass.ParseCommand("insert \"Amy\" 12345678 1 2 COP3502", out));
    CHECK_FALSE(compass.ParseCommand("insert \"Amy\" 12345678 1 1 ABC9999", out));
    CHECK(out.str() == "unsuccessful\nunsuccessful\nunsuccessful\nunsuccessful\nunsuccessful\n");
}

TEST_CASE("Three command edge cases") {
    CampusCompass compass;
    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
    ostringstream out;

    CHECK_FALSE(compass.ParseCommand("remove 00000000", out));
    CHECK(compass.ParseCommand("checkEdgeStatus 1 999", out));
    CHECK(compass.ParseCommand("isConnected 1 1", out));
    CHECK(out.str() == "unsuccessful\nDNE\nsuccessful\n");
}

TEST_CASE("Drop, remove class, remove and replace") {
    CampusCompass compass;
    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
    ostringstream out;

    REQUIRE(compass.ParseCommand("insert \"Amy\" 00000001 1 2 COP3502 MAC2311", out));
    REQUIRE(compass.ParseCommand("insert \"Ben\" 00000002 1 1 COP3502", out));
    REQUIRE(compass.ParseCommand("insert \"Cal\" 00000003 1 1 COP3502", out));
    out.str("");

    CHECK(compass.ParseCommand("replaceClass 00000001 MAC2311 COP3530", out));
    CHECK(compass.ParseCommand("dropClass 00000001 COP3530", out));
    CHECK(compass.ParseCommand("remove 00000002", out));
    CHECK(compass.ParseCommand("removeClass COP3502", out));
    CHECK_FALSE(compass.ParseCommand("remove 00000003", out));
    CHECK(out.str() == "successful\nsuccessful\nsuccessful\n2\nunsuccessful\n");
}

TEST_CASE("A class becomes unreachable after closing roads") {
    CampusCompass compass;
    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
    ostringstream out;

    REQUIRE(compass.ParseCommand("insert \"Amy\" 00000001 14 1 COP3502", out));
    out.str("");

    CHECK(compass.ParseCommand("printShortestEdges 00000001", out));
    CHECK(compass.ParseCommand("toggleEdgesClosure 4 13 23 14 23 22 23 23 24", out));
    CHECK(compass.ParseCommand("printShortestEdges 00000001", out));
    CHECK(out.str() == "Time For Shortest Edges: Amy\nCOP3502: 2\n"
                       "successful\nTime For Shortest Edges: Amy\nCOP3502: -1\n");
}
