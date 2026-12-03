// Compares the original C++ kernels with the C kernels via C++ wrappers.
#include <OvRendering/Internal/FrustumC.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <limits>
#include <iostream>
#include <vector>
#if defined(__GNUC__) || defined(__clang__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE
#endif
enum { A, B, C, D };
struct Old {
 float m_frustum[6][4] = {{-1,0,0,1},{1,0,0,1},{0,1,0,1},{0,-1,0,1},{0,0,-1,1},{0,0,1,1}};
NOINLINE bool CubeInFrustum(float x, float y, float z, float size) const
{

	for (int i = 0; i < 6; i++)
	{
		if (m_frustum[i][A] * (x - size) + m_frustum[i][B] * (y - size) + m_frustum[i][C] * (z - size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x + size) + m_frustum[i][B] * (y - size) + m_frustum[i][C] * (z - size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x - size) + m_frustum[i][B] * (y + size) + m_frustum[i][C] * (z - size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x + size) + m_frustum[i][B] * (y + size) + m_frustum[i][C] * (z - size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x - size) + m_frustum[i][B] * (y - size) + m_frustum[i][C] * (z + size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x + size) + m_frustum[i][B] * (y - size) + m_frustum[i][C] * (z + size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x - size) + m_frustum[i][B] * (y + size) + m_frustum[i][C] * (z + size) + m_frustum[i][D] > 0)
			continue;
		if (m_frustum[i][A] * (x + size) + m_frustum[i][B] * (y + size) + m_frustum[i][C] * (z + size) + m_frustum[i][D] > 0)
			continue;
		return false;
	}

	return true;
}
};
struct New {
 float m_frustum[6][4] = {{-1,0,0,1},{1,0,0,1},{0,1,0,1},{0,-1,0,1},{0,0,-1,1},{0,0,1,1}};
 NOINLINE bool CubeInFrustum(float x,float y,float z,float r) const { return ov_frustum_cube(m_frustum,x,y,z,r); }
};
struct Input { float x,y,z,r; };
int main() {
 std::vector<Input> inputs; uint32_t random = 1234;
 auto sample = [&] { random = random * 1664525u + 1013904223u; return float(random >> 8) / 16777216.0f; };
 for (int i = 0; i < 4096; ++i) inputs.push_back({sample()*4-2,sample()*4-2,sample()*4-2,sample()});
 Old old; New current; uint64_t checksum = 0;
 // Compare the original C++ implementation and C wrapper at sensitive boundaries.
 for (int i = 0; i < 200000; ++i) {
  float x = sample()*64-32, y = sample()*64-32, z = sample()*64-32, r = sample()*32;
  old.m_frustum[0][0] = sample()*64-32;
  old.m_frustum[0][1] = sample()*64-32;
  old.m_frustum[0][2] = sample()*64-32;
  float px = old.m_frustum[0][0] >= 0 ? x+r : x-r;
  float py = old.m_frustum[0][1] >= 0 ? y+r : y-r;
  float pz = old.m_frustum[0][2] >= 0 ? z+r : z-r;
  old.m_frustum[0][3] = -(old.m_frustum[0][0]*px + old.m_frustum[0][1]*py + old.m_frustum[0][2]*pz);
  for (int k = 0; k < 3; ++k) {
   std::copy(&old.m_frustum[0][0], &old.m_frustum[0][0]+4, &current.m_frustum[0][0]);
   if (old.CubeInFrustum(x,y,z,r) != current.CubeInFrustum(x,y,z,r)) {
    std::cerr << "C/C++ boundary mismatch at iteration " << i << "\n"; return 1;
   }
   old.m_frustum[0][3] = std::nextafter(old.m_frustum[0][3], k == 0 ? INFINITY : -INFINITY);
  }
 }
 old = Old{}; current = New{};
 auto measure = [&](const auto& obj, auto method) {
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < 500000; ++i) { const auto& p = inputs[i & 4095]; checksum += (obj.*method)(p.x,p.y,p.z,p.r); }
  return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/500000;
 };
 auto compare = [&](const char* name, auto oldfn, auto newfn) {
  std::vector<double> a, b;
  for (int i=0;i<7;++i) { if (i%2) { b.push_back(measure(current,newfn)); a.push_back(measure(old,oldfn)); } else { a.push_back(measure(old,oldfn)); b.push_back(measure(current,newfn)); } }
  std::sort(a.begin(),a.end()); std::sort(b.begin(),b.end());
  std::cout << name << " median ns: C++=" << a[3] << " C wrapper=" << b[3] << '\n';
 };
 compare("cube", &Old::CubeInFrustum, &New::CubeInFrustum);
 std::cout << "checksum=" << checksum << '\n';
}
