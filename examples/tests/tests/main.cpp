#include "math.hpp"
#include <cstdio>

int main() {
    if (add(20, 22) != 42 || add(-1, 1) != 0) {
        std::puts("Unexpected sum");
        return 1;
    }
    return 0;
}
