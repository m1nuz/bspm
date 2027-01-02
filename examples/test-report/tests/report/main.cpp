#include "report.hpp"
#include <iostream>
#include <sstream>

int main() {
    std::istringstream sample(R"({
        "suite":"checkout", "slow_ms":20, "tests":[
            {"name":"empty cart","passed":true,"ms":5},
            {"name":"apply discount","passed":true,"ms":12},
            {"name":"place order","passed":true,"ms":25}
        ]
    })");
    const auto ok = report::summarize(sample);
    if (!ok.passed || ok.text != "checkout: 3 passed, 0 failed, 1 slow, 42 ms total\n  SLOW  place order (25 ms)") {
        std::cerr << ok.text << '\n';
        return 2;
    }

    std::istringstream failing(R"({
        "suite":"api", "slow_ms":10, "tests":[
            {"name":"login","passed":false,"ms":10},
            {"name":"logout","passed":true,"ms":0}
        ]
    })");
    const auto failure = report::summarize(failing);
    if (failure.passed || failure.text != "api: 1 passed, 1 failed, 1 slow, 10 ms total\n  FAIL  login (10 ms)") {
        std::cerr << failure.text << '\n';
        return 3;
    }

    for (const char* invalid : {
        "not JSON",
        R"({"suite":"api","slow_ms":10,"tests":[]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":"x","passed":true}]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":"x","passed":"false","ms":1}]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":"x","passed":true,"ms":-1}]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":"x","passed":true,"ms":0.5}]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":"x","passed":true,"ms":4294967296}]})",
        R"({"suite":"api","slow_ms":10,"tests":[{"name":" ","passed":true,"ms":1}]})"
    }) {
        std::istringstream input(invalid);
        try {
            report::summarize(input);
            std::cerr << "Accepted invalid input: " << invalid << '\n';
            return 4;
        } catch (const std::exception&) {
            // A bad result must not produce a successful report.
        }
    }
}
