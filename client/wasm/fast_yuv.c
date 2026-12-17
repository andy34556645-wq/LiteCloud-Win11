#include <stdint.h>

#if defined(_WIN32)
#define EXPORT __declspec(dllexport)
#else
#define EXPORT __attribute__((visibility("default")))
#endif

/* rgba must contain width*height*4 bytes; y/u/v must have their documented plane sizes. */
EXPORT int rgba_to_yuv420(const uint8_t *rgba, uint8_t *y, uint8_t *u, uint8_t *v, int width, int height) {
    if (!rgba || !y || !u || !v || width <= 0 || height <= 0 || (width & 1) || (height & 1)) return -1;
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            const int i = (row * width + col) * 4;
            const int r = rgba[i], g = rgba[i + 1], b = rgba[i + 2];
            y[row * width + col] = (uint8_t)((66 * r + 129 * g + 25 * b + 128) / 256 + 16);
        }
    }
    for (int row = 0; row < height; row += 2) {
        for (int col = 0; col < width; col += 2) {
            int r = 0, g = 0, b = 0;
            for (int dy = 0; dy < 2; ++dy) for (int dx = 0; dx < 2; ++dx) {
                const int i = ((row + dy) * width + col + dx) * 4;
                r += rgba[i]; g += rgba[i + 1]; b += rgba[i + 2];
            }
            r /= 4; g /= 4; b /= 4;
            const int chroma = (row / 2) * (width / 2) + col / 2;
            u[chroma] = (uint8_t)((-38 * r - 74 * g + 112 * b + 128) / 256 + 128);
            v[chroma] = (uint8_t)((112 * r - 94 * g - 18 * b + 128) / 256 + 128);
        }
    }
    return 0;
}
