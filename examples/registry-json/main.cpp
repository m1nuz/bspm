#include <iostream>
#include <nlohmann/json.hpp>

int main() {
    const auto config = nlohmann::json::parse(R"({"answer":42})");
    std::cout << "registry-json: " << config.at("answer").get<int>() << '\n';
}
