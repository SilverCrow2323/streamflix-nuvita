#ifndef STREAMFLIX_YUV_H
#define STREAMFLIX_YUV_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    SF_YUV420SP_NV12 = 0,
    SF_YUV420SP_NV21 = 1
} SfYuv420SpOrder;

/*
 * Convert a semiplanar 8-bit 4:2:0 frame to packed RGBA8888.
 *
 * src_pitch is the byte stride shared by the Y and interleaved chroma planes.
 * src_height is the allocated/aligned Y-plane height, not the visible height;
 * the chroma plane begins at src + src_pitch * src_height.
 * dst_pitch is the destination byte stride and must be >= width * 4.
 *
 * The conversion uses the BT.601 limited-range matrix commonly used by
 * SceAvPlayer output. Returns 0 on success and -1 for invalid arguments.
 */
int sf_yuv420sp_to_rgba8888(
    const uint8_t *src,
    unsigned int width,
    unsigned int height,
    unsigned int src_pitch,
    unsigned int src_height,
    SfYuv420SpOrder order,
    uint8_t *dst,
    unsigned int dst_pitch
);

#endif
