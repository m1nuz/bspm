#include <fmt/format.h>
#include <spdlog/spdlog.h>

int main() {
    spdlog::set_pattern("%v");
    const auto label = fmt::format("registry-{}", "spdlog");
    spdlog::info("{}: {}", label, 42);
}
