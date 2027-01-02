#include "report.hpp"
#include <spdlog/spdlog.h>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Usage: test-report [results.json]\n";
        return 2;
    }
    const char* path = argc == 2 ? argv[1] : "results.json";
    std::ifstream input(path);
    if (!input) {
        std::cerr << "Cannot open " << path << '\n';
        return 2;
    }
    try {
        const auto summary = report::summarize(input);
        spdlog::set_pattern("%v");
        spdlog::info(summary.text);
        return summary.passed ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << path << ": " << error.what() << '\n';
        return 2;
    }
}
