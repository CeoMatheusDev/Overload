#include <OvRendering/Internal/FrustumC.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

/* Reference for the original six-plane/eight-corner C++ implementation. */
static int old_cube(const float p[6][4], float x, float y, float z, float size)
{
    for (int i = 0; i < 6; ++i)
    {
        int any = 0;
        for (int corner = 0; corner < 8; ++corner)
        {
            float cx = (corner & 1) ? x + size : x - size;
            float cy = (corner & 2) ? y + size : y - size;
            float cz = (corner & 4) ? z + size : z - size;
            if (p[i][0] * cx + p[i][1] * cy + p[i][2] * cz + p[i][3] > 0) { any = 1; break; }
        }
        if (!any) return 0;
    }
    return 1;
}
static uint32_t state = 0x12345678;
static float sample(void)
{
    state = state * 1664525u + 1013904223u;
    return (float)((int)(state >> 16) - 32768) / 1000.0f;
}
static void check(const float p[6][4], float x, float y, float z, float r)
{
    assert(ov_frustum_cube(p, x, y, z, r) == old_cube(p, x, y, z, r));
}
int main(void)
{
    const float box[6][4] = {
        {-1,0,0,1}, {1,0,0,1}, {0,1,0,1},
        {0,-1,0,1}, {0,0,-1,1}, {0,0,1,1}
    };
    assert(!ov_frustum_cube(box, 2, 0, 0, 1));
    assert(ov_frustum_cube(box, 1.5f, 0, 0, 1));
    const float edge[] = {0.0f, -0.0f, 1.0f, -1.0f, INFINITY, -INFINITY, NAN};
    for (unsigned i = 0; i < sizeof(edge) / sizeof(edge[0]); ++i)
        for (unsigned j = 0; j < sizeof(edge) / sizeof(edge[0]); ++j)
            check(box, edge[i], edge[j], 0.5f, edge[j]);
    for (int n = 0; n < 100000; ++n)
    {
        float p[6][4];
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 4; ++j) p[i][j] = sample();
        float x = sample(), y = sample(), z = sample(), r = sample();
        check((const float (*)[4])p, x, y, z, r);
    }
    /* Stress near the exact separating plane and exceptional coefficients. */
    for (int n = 0; n < 200000; ++n)
    {
        float p[6][4] = {{0}};
        for (int i = 0; i < 6; ++i) p[i][3] = 1;
        float x = sample(), y = sample(), z = sample(), r = fabsf(sample());
        p[0][0] = sample(); p[0][1] = sample(); p[0][2] = sample();
        float px = p[0][0] >= 0 ? x + r : x - r;
        float py = p[0][1] >= 0 ? y + r : y - r;
        float pz = p[0][2] >= 0 ? z + r : z - r;
        p[0][3] = -(p[0][0] * px + p[0][1] * py + p[0][2] * pz);
        for (int j = 0; j < 3; ++j) {
            check((const float (*)[4])p, x, y, z, r);
            p[0][3] = nextafterf(p[0][3], j == 0 ? INFINITY : -INFINITY);
        }
    }
    for (unsigned i = 0; i < sizeof(edge) / sizeof(edge[0]); ++i) {
        float p[6][4] = {{0}};
        for (int j = 0; j < 6; ++j) p[j][3] = 1;
        p[0][0] = edge[i];
        check((const float (*)[4])p, 1, -1, 0, 1);
    }
    puts("C17 frustum regression tests passed.");
}
