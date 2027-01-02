import report.stats;

#include "report.hpp"
#include <fmt/format.h>
#include <nlohmann/json.hpp>
#include <limits>
#include <stdexcept>

namespace report {
namespace {

using Json = nlohmann::json;

std::string label(const Json& object, const char* key) {
    auto value = object.at(key).get<std::string>();
    if (value.find_first_not_of(" \t") == std::string::npos || value.find_first_of("\r\n") != std::string::npos) {
        throw std::invalid_argument(fmt::format("{} must be a nonempty single-line string", key));
    }
    return value;
}

unsigned milliseconds(const Json& object, const char* key) {
    const auto& value = object.at(key);
    if (!value.is_number_unsigned() || value.get<unsigned long long>() > std::numeric_limits<unsigned>::max()) {
        throw std::invalid_argument(fmt::format("{} must be an unsigned 32-bit integer", key));
    }
    return value.get<unsigned>();
}

} // namespace

Summary summarize(std::istream& input) {
    const auto data = Json::parse(input);
    const auto suite = label(data, "suite");
    Stats stats{milliseconds(data, "slow_ms")};
    const auto& tests = data.at("tests");
    if (!tests.is_array() || tests.empty()) {
        throw std::invalid_argument("tests must be a nonempty array");
    }

    std::string details;
    for (const auto& test : tests) {
        const auto name = label(test, "name");
        const bool passed = test.at("passed").get<bool>();
        const unsigned ms = milliseconds(test, "ms");
        stats.record(passed, ms);
        if (!passed || stats.is_slow(ms)) {
            details += fmt::format("\n  {}  {} ({} ms)", passed ? "SLOW" : "FAIL", name, ms);
        }
    }
    return {fmt::format("{}: {} passed, {} failed, {} slow, {} ms total{}", suite,
                        stats.passed, stats.failed, stats.slow, stats.total_ms, details),
            stats.failed == 0};
}

} // namespace report
