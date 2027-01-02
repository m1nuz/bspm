#include <zlib.h>
#include <cstdio>
#include <cstring>
#include <vector>

int main() {
    const Bytef input[] = "BSPM C and C++";
    uLongf size = compressBound(sizeof input);
    std::vector<Bytef> compressed(size);
    if (compress(compressed.data(), &size, input, sizeof input) != Z_OK) {
        return 1;
    }

    Bytef output[sizeof input];
    uLongf length = sizeof output;
    if (uncompress(output, &length, compressed.data(), size) != Z_OK
        || length != sizeof input || std::memcmp(input, output, sizeof input) != 0) {
        return 1;
    }
    std::printf("registry-zlib: %s\n", zlibVersion());
    return 0;
}
