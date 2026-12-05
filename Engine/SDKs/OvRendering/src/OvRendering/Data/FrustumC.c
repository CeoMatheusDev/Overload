/** Low-level frustum intersection routines. See FrustumC.h for the contract. */
#include "OvRendering/Internal/FrustumC.h"
#include <math.h>

enum { A = 0, B = 1, C = 2, D = 3 };

bool ov_frustum_cube(const float planes[6][4], float x, float y, float z, float size)
{

	/* For bounded finite inputs, the corner furthest along the plane normal
	 * has the greatest signed distance. Use the same expression order as the
	 * original corner checks; retain the original path for unusual values. */
	if (size >= 0.0f && size <= 1.0e10f &&
		fabsf(x) <= 1.0e10f && fabsf(y) <= 1.0e10f && fabsf(z) <= 1.0e10f)
	{
		int safe = 1;
		for (int i = 0; i < 6 && safe; ++i)
			for (int j = 0; j < 4; ++j)
				if (!(fabsf(planes[i][j]) <= 1.0e10f)) { safe = 0; break; }
		if (safe)
		{
			for (int i = 0; i < 6; ++i)
			{
				const float px = planes[i][A] >= 0 ? x + size : x - size;
				const float py = planes[i][B] >= 0 ? y + size : y - size;
				const float pz = planes[i][C] >= 0 ? z + size : z - size;
				if (!(planes[i][A] * px + planes[i][B] * py + planes[i][C] * pz + planes[i][D] > 0))
					return 0;
			}
			return 1;
		}
	}

	for (int i = 0; i < 6; i++)
	{
		if (planes[i][A] * (x - size) + planes[i][B] * (y - size) + planes[i][C] * (z - size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x + size) + planes[i][B] * (y - size) + planes[i][C] * (z - size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x - size) + planes[i][B] * (y + size) + planes[i][C] * (z - size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x + size) + planes[i][B] * (y + size) + planes[i][C] * (z - size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x - size) + planes[i][B] * (y - size) + planes[i][C] * (z + size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x + size) + planes[i][B] * (y - size) + planes[i][C] * (z + size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x - size) + planes[i][B] * (y + size) + planes[i][C] * (z + size) + planes[i][D] > 0)
			continue;
		if (planes[i][A] * (x + size) + planes[i][B] * (y + size) + planes[i][C] * (z + size) + planes[i][D] > 0)
			continue;
		return 0;
	}

	return 1;
}
