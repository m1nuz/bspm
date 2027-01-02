#include <geometry.hpp>
#include <glm/geometric.hpp>
#include <cstdio>

int main() {
    const glm::vec3 vector{1, 2, 3};
    const auto result = glm::dot(vector, scale(vector, 3));
    std::printf("registry-glm: %.0f\n", result);
    return result == 42 ? 0 : 1;
}
