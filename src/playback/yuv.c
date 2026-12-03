#include "playback/yuv.h"

static uint8_t sf_clamp_u8(int value)
{
    if (value < 0) return 0;
    if (value > 255) return 255;
    return (uint8_t)value;
}

int sf_yuv420sp_to_rgba8888(
    const uint8_t *src,
    unsigned int width,
    unsigned int height,
    unsigned int src_pitch,
    unsigned int src_height,
    SfYuv420SpOrder order,
    uint8_t *dst,
    unsigned int dst_pitch)
{
    const uint8_t *y_plane;
    const uint8_t *uv_plane;
    unsigned int x;
    unsigned int y;

    if (src == NULL || dst == NULL || width == 0 || height == 0 ||
        width > 0x3fffffffU ||
        src_pitch < width + (width & 1U) || src_height < height ||
        dst_pitch < width * 4U ||
        (size_t)src_pitch > (size_t)-1 / src_height ||
        (order != SF_YUV420SP_NV12 && order != SF_YUV420SP_NV21)) {
        return -1;
    }

    y_plane = src;
    uv_plane = src + (size_t)src_pitch * src_height;

    for (y = 0; y < height; ++y) {
        const uint8_t *y_row = y_plane + (size_t)y * src_pitch;
        const uint8_t *uv_row = uv_plane + (size_t)(y / 2U) * src_pitch;
        uint8_t *dst_row = dst + (size_t)y * dst_pitch;

        for (x = 0; x < width; ++x) {
            unsigned int chroma_x = (x / 2U) * 2U;
            int yy = (int)y_row[x] - 16;
            int first = (int)uv_row[chroma_x] - 128;
            int second = (int)uv_row[chroma_x + 1U] - 128;
            int u = order == SF_YUV420SP_NV12 ? first : second;
            int v = order == SF_YUV420SP_NV12 ? second : first;
            int c = yy < 0 ? 0 : yy;
            int r = (298 * c + 409 * v + 128) >> 8;
            int g = (298 * c - 100 * u - 208 * v + 128) >> 8;
            int b = (298 * c + 516 * u + 128) >> 8;
            uint8_t *pixel = dst_row + (size_t)x * 4U;

            pixel[0] = sf_clamp_u8(r);
            pixel[1] = sf_clamp_u8(g);
            pixel[2] = sf_clamp_u8(b);
            pixel[3] = 255;
        }
    }

    return 0;
}
