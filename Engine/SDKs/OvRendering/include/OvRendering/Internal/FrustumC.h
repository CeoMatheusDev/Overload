/**
 * Internal C17 frustum intersection kernels shared with the C++ renderer.
 * All arguments are borrowed; planes points to six initialized planes of four
 * floats (a, b, c, d). No memory is allocated or retained. Returns true for
 * inside/intersecting. A cube with no strictly positive corner for a plane is
 * outside, preserving the renderer's boundary and non-finite behavior.
 * Compile without fast-math: exceptional inputs and IEEE comparisons matter.
 */
#ifndef OV_RENDERING_INTERNAL_FRUSTUM_C_H
#define OV_RENDERING_INTERNAL_FRUSTUM_C_H

#ifndef __cplusplus
#include <stdbool.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

bool ov_frustum_cube(const float planes[6][4], float x, float y, float z, float half_size);

#ifdef __cplusplus
}
#endif
#endif
