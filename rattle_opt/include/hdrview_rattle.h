// SPDX-License-Identifier: MIT
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Preconditions for horizontal kernels:
// - non-NULL pointers, dst_row non-aliasing src_row/taps
// - 1 <= w <= 65536, rx <= 4096
// - src_len >= w, dst_len >= w, taps_len == 2 * rx + 1
int32_t hdrview_conv_horiz_row_base(
    const float *src_row, size_t src_len,
    float *dst_row, size_t dst_len,
    size_t w,
    const float *taps, size_t taps_len,
    size_t rx);

int32_t hdrview_conv_horiz_row_opt(
    const float *src_row, size_t src_len,
    float *dst_row, size_t dst_len,
    size_t w,
    const float *taps, size_t taps_len,
    size_t rx);

// Preconditions for vertical kernels:
// - non-NULL pointers, dst_row non-aliasing horiz/taps_y
// - 1 <= w <= 65536, ry <= 4096, rows <= 65536, y + 2 * ry < rows
// - horiz_len >= rows * w, dst_len >= w, taps_y_len == 2 * ry + 1
int32_t hdrview_conv_vert_row_base(
    const float *horiz, size_t horiz_len,
    float *dst_row, size_t dst_len,
    size_t w,
    size_t rows,
    size_t y,
    const float *taps_y, size_t taps_y_len,
    size_t ry);

int32_t hdrview_conv_vert_row_opt(
    const float *horiz, size_t horiz_len,
    float *dst_row, size_t dst_len,
    size_t w,
    size_t rows,
    size_t y,
    const float *taps_y, size_t taps_y_len,
    size_t ry);

#ifdef __cplusplus
}
#endif
