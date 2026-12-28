/**
* @project: Overload
* @licence: MIT
*
* Smoke test for the runtime UI batch builder (Phase 2, CPU side).
* Checks NDC conversion, transforms, UV mapping, color packing, batch splitting by texture and clip,
* and that storage is reused between frames (no reallocation after warm-up).
*
* Build (from repo root, after `make OvMaths config=debug_x64`):
*   clang++ -std=c++20 -O1 -g -fsanitize=undefined -ISources/OvCore/include -ISources/OvMaths/include \
*     Tests/UIBatchSmokeTest.cpp Sources/OvCore/src/OvCore/UI/UIBatch.cpp Bin/Debug/OvMaths/libOvMaths.a -o ui_batch_smoke_test
* Run: ./ui_batch_smoke_test   (exit code 0 = all checks passed)
*/

#include <cmath>
#include <cstdio>

#include <OvCore/UI/UIBatch.h>

using namespace OvCore::UI;
using V2 = OvMaths::FVector2;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool Near(float p_a, float p_b) { return std::fabs(p_a - p_b) < 1e-3f; }

static UIQuad MakeQuad(float p_x, float p_y, float p_w, float p_h, uint64_t p_texture = 0)
{
	UIQuad quad;
	quad.rect = ResolvedRect{ V2(p_x, p_y), V2(p_w, p_h) };
	quad.textureKey = p_texture;
	return quad;
}

static void TestNdcCorners()
{
	UIBatchBuilder builder;
	builder.Begin(V2(200.0f, 100.0f));
	builder.AddQuad(MakeQuad(0.0f, 0.0f, 200.0f, 100.0f));

	const auto& v = builder.Vertices();
	CHECK(v.size() == 4);
	// Bottom-left, bottom-right, top-right, top-left
	CHECK(Near(v[0].x, -1.0f) && Near(v[0].y, -1.0f));
	CHECK(Near(v[1].x, 1.0f) && Near(v[1].y, -1.0f));
	CHECK(Near(v[2].x, 1.0f) && Near(v[2].y, 1.0f));
	CHECK(Near(v[3].x, -1.0f) && Near(v[3].y, 1.0f));
	CHECK(builder.QuadCount() == 1);
	CHECK(builder.Batches().size() == 1);
	CHECK(builder.Batches()[0].indexCount == 6 && builder.Batches()[0].firstIndex == 0);
}

static void TestTransformAndRotation()
{
	UIBatchBuilder builder;
	builder.Begin(V2(200.0f, 100.0f));

	// Translation: a 10x10 quad at local origin moved to canvas (100, 50) -> NDC (0, 0) bottom-left corner
	UIQuad moved = MakeQuad(0.0f, 0.0f, 10.0f, 10.0f);
	moved.transform = OvMaths::FMatrix4::Translation(OvMaths::FVector3(100.0f, 50.0f, 0.0f));
	builder.AddQuad(moved);
	CHECK(Near(builder.Vertices()[0].x, 0.0f) && Near(builder.Vertices()[0].y, 0.0f));

	// Rotation by 90 degrees around the origin: local corner (1,0) -> canvas (0,1)
	builder.Begin(V2(2.0f, 2.0f));
	UIQuad rotated = MakeQuad(0.0f, 0.0f, 1.0f, 1.0f);
	rotated.transform = OvMaths::FMatrix4::RotationOnAxisZ(1.5707963f);
	builder.AddQuad(rotated);
	// Canvas (0,1) on a 2x2 canvas is NDC (-1, 0)
	CHECK(Near(builder.Vertices()[1].x, -1.0f) && Near(builder.Vertices()[1].y, 0.0f));
}

static void TestUvAndColor()
{
	UIBatchBuilder builder;
	builder.Begin(V2(100.0f, 100.0f));
	UIQuad quad = MakeQuad(0.0f, 0.0f, 100.0f, 100.0f);
	quad.uvMin = V2(0.25f, 0.5f);
	quad.uvMax = V2(0.75f, 1.0f);
	quad.color = 0x80402010u;
	builder.AddQuad(quad);

	const auto& v = builder.Vertices();
	CHECK(Near(v[0].u, 0.25f) && Near(v[0].v, 0.5f));
	CHECK(Near(v[2].u, 0.75f) && Near(v[2].v, 1.0f));
	CHECK(v[0].color == 0x80402010u && v[3].color == 0x80402010u);
}

static void TestBatchSplitting()
{
	UIBatchBuilder builder;
	builder.Begin(V2(100.0f, 100.0f));

	// Same texture: one batch
	builder.AddQuad(MakeQuad(0, 0, 1, 1, 7));
	builder.AddQuad(MakeQuad(1, 0, 1, 1, 7));
	builder.AddQuad(MakeQuad(2, 0, 1, 1, 7));
	CHECK(builder.Batches().size() == 1);
	CHECK(builder.Batches()[0].indexCount == 18);

	// Texture change: new batch
	builder.AddQuad(MakeQuad(3, 0, 1, 1, 9));
	CHECK(builder.Batches().size() == 2);
	CHECK(builder.Batches()[1].firstIndex == 18 && builder.Batches()[1].indexCount == 6);
	CHECK(builder.Batches()[1].textureKey == 9);

	// Clip change with same texture: new batch, clip recorded
	UIQuad clipped = MakeQuad(4, 0, 1, 1, 9);
	clipped.hasClip = true;
	clipped.clip = ResolvedRect{ V2(0, 0), V2(50, 50) };
	builder.AddQuad(clipped);
	CHECK(builder.Batches().size() == 3);
	CHECK(builder.Batches()[2].hasClip && builder.Batches()[2].clip.size.x == 50.0f);

	// Same clip again: merged into the clipped batch
	builder.AddQuad(clipped);
	CHECK(builder.Batches().size() == 3);
	CHECK(builder.Batches()[2].indexCount == 12);

	// Back to no clip: new batch
	builder.AddQuad(MakeQuad(5, 0, 1, 1, 9));
	CHECK(builder.Batches().size() == 4);
	CHECK(!builder.Batches()[3].hasClip);

	// Total indices cover every quad exactly once
	uint32_t total = 0;
	for (const auto& batch : builder.Batches()) total += batch.indexCount;
	CHECK(total == builder.QuadCount() * 6);
	CHECK(builder.QuadCount() == 7);
}

static void TestMemoryReuse()
{
	UIBatchBuilder builder;
	auto frame = [&builder]()
	{
		builder.Begin(V2(100.0f, 100.0f));
		for (int i = 0; i < 64; ++i) builder.AddQuad(MakeQuad(float(i), 0, 1, 1, uint64_t(i % 3)));
	};

	frame(); // warm-up
	const auto* verticesData = builder.Vertices().data();
	const auto verticesCapacity = builder.Vertices().capacity();
	const auto* batchesData = builder.Batches().data();
	const auto batchesCapacity = builder.Batches().capacity();

	for (int i = 0; i < 10; ++i) frame();

	CHECK(builder.Vertices().data() == verticesData);
	CHECK(builder.Vertices().capacity() == verticesCapacity);
	CHECK(builder.Batches().data() == batchesData);
	CHECK(builder.Batches().capacity() == batchesCapacity);
	CHECK(builder.QuadCount() == 64);
}

int main()
{
	TestNdcCorners();
	TestTransformAndRotation();
	TestUvAndColor();
	TestBatchSplitting();
	TestMemoryReuse();

	std::printf("%d/%d checks passed\n", g_checks - g_failures, g_checks);
	return g_failures == 0 ? 0 : 1;
}
