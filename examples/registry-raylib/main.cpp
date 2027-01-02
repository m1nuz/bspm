#include <raylib.h>
#include <cstdio>

int main() {
    // Exercise core and image functions without opening a window.
    if (IsWindowReady()) return 1;
    Image image = GenImageColor(2, 2, BLACK);
    if (!image.data) return 1;
    ImageDrawPixel(&image, 1, 0, Color{42, 0, 0, 255});
    const Color pixel = GetImageColor(image, 1, 0);
    UnloadImage(image);
    std::printf("registry-raylib: %d\n", pixel.r);
    return pixel.r == 42 ? 0 : 1;
}
