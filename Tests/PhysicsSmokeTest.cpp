/**
* Standalone smoke test for the OvPhysics module (not part of the premake
* build). It exercises the physics behaviour end-to-end against the real
* Bullet world: fixed-step accumulation, resting/sleeping, collision and
* trigger events (including deferred dispatch), kinematic carrying,
* gravity scale, damping, CCD, enriched raycasts, sphere casts, overlaps,
* cylinders/planes and parented transforms.
*
* Build (from the repository root):
*   g++ -std=c++20 -O2 -pthread \
*     -ISources/OvPhysics/include -ISources/OvMaths/include \
*     -ISources/OvTools/include -ISources/OvDebug/include \
*     -IDependencies/bullet3 -IDependencies/bullet3/bullet \
*     Tests/PhysicsSmokeTest.cpp \
*     (all OvPhysics and OvMaths .cpp sources, plus the OvDebug sources \
*      listed below; on GCC < 13 exclude Assertion.cpp and SystemCalls.cpp, \
*      the stub above replaces the latter) \
*     Sources/OvDebug/src/OvDebug/*.cpp \
*     $(find Dependencies/bullet3/bullet/BulletCollision \
*            Dependencies/bullet3/bullet/BulletDynamics \
*            Dependencies/bullet3/bullet/LinearMath -name '*.cpp') \
*     -o /tmp/physics_smoke_test && /tmp/physics_smoke_test
*/

#include <cmath>
#include <cstdio>
#include <memory>

/* The OvDebug file logger references this OvTools helper, whose translation
 * unit needs <format> (unavailable on GCC < 13): stub it for the test when
 * the toolchain cannot compile the real implementation. */
#include <OvTools/Utils/SystemCalls.h>
#if defined(__GNUC__) && !defined(__clang__) && (__GNUC__ < 13)
namespace OvTools::Utils
{
	std::string SystemCalls::GetPathToAppdata() { return "/tmp"; }
}
#endif

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalBox.h>
#include <OvPhysics/Entities/PhysicalCapsule.h>
#include <OvPhysics/Entities/PhysicalCylinder.h>
#include <OvPhysics/Entities/PhysicalPlane.h>
#include <OvPhysics/Entities/PhysicalSphere.h>

using namespace OvPhysics::Entities;
using namespace OvPhysics::Core;
using namespace OvPhysics::Settings;
using OvMaths::FVector3;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, msg) do { \
	++g_checks; \
	if (!(cond)) { ++g_failures; std::printf("  FAIL: %s (%s:%d)\n", msg, __FILE__, __LINE__); } \
} while (0)

#define CHECK_NEAR(actual, expected, tolerance, msg) do { \
	++g_checks; \
	const float a_ = (actual); const float e_ = (expected); \
	if (!(std::abs(a_ - e_) <= (tolerance))) { ++g_failures; \
		std::printf("  FAIL: %s (got %.4f, expected %.4f +/- %.4f)\n", msg, a_, e_, (float)(tolerance)); } \
} while (0)

static PhysicsEngine& MakeEngine()
{
	static PhysicsEngine engine(PhysicsSettings{});
	return engine;
}

static void StepSeconds(PhysicsEngine& engine, float seconds)
{
	constexpr float dt = 1.f / 60.f;

	for (float t = 0.f; t < seconds; t += dt)
		engine.Update(dt);
}

static void Place(PhysicalObject& object, const FVector3& position)
{
	object.GetTransform().SetLocalPosition(position);
}

struct EventCounter
{
	int collisionEnter = 0;
	int collisionStay = 0;
	int collisionExit = 0;
	int triggerEnter = 0;
	int triggerStay = 0;
	int triggerExit = 0;

	void Attach(PhysicalObject& object)
	{
		object.CollisionStartEvent += [this](PhysicalObject&) { ++collisionEnter; };
		object.CollisionStayEvent += [this](PhysicalObject&) { ++collisionStay; };
		object.CollisionStopEvent += [this](PhysicalObject&) { ++collisionExit; };
		object.TriggerStartEvent += [this](PhysicalObject&) { ++triggerEnter; };
		object.TriggerStayEvent += [this](PhysicalObject&) { ++triggerStay; };
		object.TriggerStopEvent += [this](PhysicalObject&) { ++triggerExit; };
	}
};

static void TestFallRestSleepAndWake()
{
	std::printf("[fall / rest / sleep / wake]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;
	auto sphere = std::make_unique<PhysicalSphere>(0.5f);
	Place(*sphere, { 0.f, 3.f, 0.f });

	EventCounter counter;
	counter.Attach(*sphere);

	StepSeconds(engine, 4.f);

	const float y = sphere->GetTransform().GetWorldPosition().y;
	CHECK_NEAR(y, 0.5f, 0.12f, "sphere rests on plane at its radius");
	CHECK(counter.collisionEnter == 1, "exactly one CollisionEnter on landing");
	CHECK(counter.collisionStay >= 1, "CollisionStay fired while resting");
	CHECK(counter.collisionExit == 0, "no CollisionExit while resting");
	CHECK(sphere->IsSleeping(), "resting sphere eventually sleeps");
	CHECK(std::abs(sphere->GetLinearVelocity().y) < 0.05f, "resting sphere velocity ~ 0");

	/* Wake up by impulse */
	sphere->WakeUp();
	sphere->AddImpulse({ 0.f, 5.f, 0.f });
	StepSeconds(engine, 0.25f);
	CHECK(sphere->GetTransform().GetWorldPosition().y > y + 0.3f, "impulse wakes and lifts the sphere");
	CHECK(counter.collisionExit == 1, "CollisionExit fired once after leaving the ground");

	/* Teleport externally: dynamic body sync should follow */
	StepSeconds(engine, 2.f); // settle again (may or may not be asleep)
	Place(*sphere, { 0.f, 6.f, 0.f });
	StepSeconds(engine, 0.2f);
	CHECK(sphere->GetTransform().GetWorldPosition().y < 5.8f, "externally moved sphere falls from new position");
}

static void TestFixedStepAccumulation()
{
	std::printf("[fixed step accumulation]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere sphere(0.5f);
	Place(sphere, { 30.f, 3.f, 0.f });

	const float y0 = sphere.GetTransform().GetWorldPosition().y;

	CHECK(!engine.Update(0.f), "Update(0) performs no step");
	CHECK(!engine.Update(1.f / 120.f), "sub-step frame time does not step yet");
	CHECK(sphere.GetTransform().GetWorldPosition().y == y0, "no movement before a full fixed step");
	CHECK(engine.Update(1.f / 120.f), "accumulated time triggers a step");
}

static void TestTriggerPassThrough()
{
	std::printf("[trigger pass-through]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;

	PhysicalBox triggerBox({ 2.f, 0.5f, 2.f });
	triggerBox.SetMass(0.f);
	triggerBox.SetTrigger(true);
	Place(triggerBox, { 0.f, 2.f, 0.f });

	PhysicalSphere sphere(0.5f);
	Place(sphere, { 0.f, 4.f, 0.f });

	EventCounter sphereEvents;
	EventCounter triggerEvents;
	sphereEvents.Attach(sphere);
	triggerEvents.Attach(triggerBox);

	StepSeconds(engine, 3.f);

	CHECK(triggerEvents.triggerEnter == 1, "trigger got exactly one TriggerEnter");
	CHECK(triggerEvents.triggerStay >= 1, "trigger got TriggerStay");
	CHECK(triggerEvents.triggerExit == 1, "trigger got exactly one TriggerExit");
	CHECK(triggerEvents.collisionEnter == 0, "trigger got no CollisionEnter (trigger/trigger filtering)");
	CHECK(sphereEvents.triggerEnter == 0, "solid sphere got no TriggerEnter from a trigger");
	CHECK(sphereEvents.collisionEnter == 1, "sphere collided with the ground plane exactly once");
	CHECK_NEAR(sphere.GetTransform().GetWorldPosition().y, 0.5f, 0.12f, "sphere passed through trigger and rests on ground");
}

static void TestBothTriggersNotify()
{
	std::printf("[trigger/trigger pair]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalBox a({ 1.f, 1.f, 1.f });
	a.SetMass(0.f);
	a.SetTrigger(true);
	Place(a, { 40.f, 5.f, 0.f });

	PhysicalBox b({ 1.f, 1.f, 1.f });
	b.SetMass(0.f);
	b.SetTrigger(true);
	Place(b, { 40.f, 5.f, 0.f });

	EventCounter eventsA;
	EventCounter eventsB;
	eventsA.Attach(a);
	eventsB.Attach(b);

	StepSeconds(engine, 0.5f);

	CHECK(eventsA.triggerEnter == 1, "first trigger notified");
	CHECK(eventsB.triggerEnter == 1, "second trigger notified (both-trigger pairs used to be silent)");
}

static void TestDestroyInsideHandler()
{
	std::printf("[destroy body inside collision handler]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;

	auto sphere = std::make_unique<PhysicalSphere>(0.5f);
	Place(*sphere, { 60.f, 3.f, 0.f });

	sphere->CollisionStartEvent += [&sphere](PhysicalObject&)
	{
		/* Destroying the body from inside a collision handler used to run
		 * during Bullet's stepSimulation; events are deferred now. */
		sphere.reset();
	};

	StepSeconds(engine, 2.f);
	CHECK(sphere == nullptr, "sphere destroyed itself in handler without crashing");

	/* Engine must still be usable afterwards */
	PhysicalSphere other(0.5f);
	Place(other, { 60.f, 3.f, 0.f });
	StepSeconds(engine, 2.f);
	CHECK_NEAR(other.GetTransform().GetWorldPosition().y, 0.5f, 0.15f, "engine still simulates after handler destruction");
}

static void TestKinematicCarry()
{
	std::printf("[kinematic platform carries sphere]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalBox ground({ 20.f, 0.5f, 5.f });
	ground.SetMass(0.f);
	Place(ground, { 0.f, -0.5f, 0.f });

	PhysicalBox platform({ 3.f, 0.25f, 3.f });
	platform.SetKinematic(true);
	platform.SetFriction(1.f);
	Place(platform, { 0.f, 0.25f, 0.f });

	PhysicalSphere sphere(0.5f);
	sphere.SetFriction(1.f);
	Place(sphere, { 0.f, 1.2f, 0.f });

	StepSeconds(engine, 1.f); // settle on the platform

	constexpr float dt = 1.f / 60.f;
	float kinematicVx = 0.f;

	for (int i = 0; i < 60; ++i)
	{
		FVector3 pos = platform.GetTransform().GetLocalPosition();
		pos.x += 2.f * dt;
		platform.GetTransform().SetLocalPosition(pos);
		engine.Update(dt);
		kinematicVx = platform.GetLinearVelocity().x;
	}

	const float sphereX = sphere.GetTransform().GetWorldPosition().x;
	CHECK_NEAR(kinematicVx, 2.f, 0.6f, "kinematic velocity is derived from transform movement");
	CHECK(sphereX > 0.5f, "sphere is carried by the moving kinematic platform");
}

static void TestMassZeroAndGravityScale()
{
	std::printf("[mass 0 static / gravity scale]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;

	PhysicalSphere floating(0.5f);
	floating.SetMass(0.f);
	Place(floating, { 80.f, 3.f, 0.f });

	PhysicalSphere zeroGravity(0.5f);
	zeroGravity.SetGravityScale(0.f);
	Place(zeroGravity, { 82.f, 3.f, 0.f });

	PhysicalSphere normal(0.5f);
	Place(normal, { 84.f, 3.f, 0.f });

	StepSeconds(engine, 1.5f);

	CHECK_NEAR(floating.GetTransform().GetWorldPosition().y, 3.f, 0.01f, "mass-0 sphere never falls");
	CHECK_NEAR(zeroGravity.GetTransform().GetWorldPosition().y, 3.f, 0.01f, "gravity-scale-0 sphere never falls");
	CHECK(normal.GetTransform().GetWorldPosition().y < 1.f, "normal sphere falls");
}

static void TestDamping()
{
	std::printf("[damping]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere undamped(0.5f);
	undamped.SetGravityScale(0.f);
	undamped.SetLinearDamping(0.f);
	undamped.SetLinearVelocity({ 10.f, 0.f, 0.f });
	Place(undamped, { 100.f, 2.f, 0.f });

	PhysicalSphere damped(0.5f);
	damped.SetGravityScale(0.f);
	damped.SetLinearDamping(0.9f);
	damped.SetLinearVelocity({ 10.f, 0.f, 0.f });
	Place(damped, { 100.f, 2.f, 6.f });

	StepSeconds(engine, 1.f);

	const float undampedX = undamped.GetTransform().GetWorldPosition().x;
	const float dampedX = damped.GetTransform().GetWorldPosition().x;

	CHECK_NEAR(undampedX, 110.f, 0.5f, "undamped sphere travels ~10m in 1s");
	CHECK(dampedX < undampedX - 3.f, "heavily damped sphere travels much less");
}

static void TestRaycastEnriched()
{
	std::printf("[raycast enrichment + filter]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere sphere(1.f);
	sphere.SetMass(0.f);
	Place(sphere, { 0.f, 5.f, 0.f });

	PhysicalBox box({ 0.5f, 0.5f, 0.5f });
	box.SetMass(0.f);
	Place(box, { 0.f, 0.f, 0.f });

	StepSeconds(engine, 0.1f); // register transforms with Bullet

	/* Non-normalized direction: distance must stay in world units */
	auto hit = engine.Raycast({ 0.f, 10.f, 0.f }, { 0.f, -2.f, 0.f }, 20.f);

	CHECK(hit.has_value(), "raycast hits");
	if (hit)
	{
		CHECK(hit->FirstResultObject == &sphere, "closest hit is the sphere");
		CHECK(hit->ResultObjects.size() == 2, "both objects reported");
		CHECK_NEAR(hit->HitPoint.y, 6.f, 0.1f, "hit point on sphere top");
		CHECK_NEAR(hit->HitNormal.y, 1.f, 0.05f, "hit normal points up");
		CHECK_NEAR(hit->HitDistance, 4.f, 0.1f, "hit distance from origin");
	}

	/* Filter mask on collision groups */
	sphere.SetCollisionGroup(2);
	auto filtered = engine.Raycast({ 0.f, 10.f, 0.f }, { 0.f, -1.f, 0.f }, 20.f, 1);
	CHECK(filtered.has_value(), "filtered raycast still hits the box");
	if (filtered)
		CHECK(filtered->FirstResultObject == &box, "filtered raycast skips group-2 sphere");

	auto miss = engine.Raycast({ 0.f, 10.f, 0.f }, { 0.f, 1.f, 0.f }, 20.f);
	CHECK(!miss.has_value(), "raycast pointing away misses");
}

static void TestSphereCastAndOverlap()
{
	std::printf("[sphere cast / overlap sphere]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere target(1.f);
	target.SetMass(0.f);
	Place(target, { 0.f, 5.f, 0.f });

	StepSeconds(engine, 0.1f);

	auto hit = engine.SphereCast({ 0.f, 10.f, 0.f }, { 0.f, -1.f, 0.f }, 0.5f, 20.f);
	CHECK(hit.has_value(), "sphere cast hits");
	if (hit)
	{
		CHECK(hit->FirstResultObject == &target, "sphere cast closest object");
		CHECK_NEAR(hit->HitDistance, 3.5f, 0.2f, "sphere cast distance accounts for cast radius");
	}

	auto overlapping = engine.OverlapSphere({ 0.f, 5.f, 0.f }, 0.6f);
	CHECK(std::find(overlapping.begin(), overlapping.end(), &target) != overlapping.end(),
		"overlap sphere finds the target at its center");

	auto empty = engine.OverlapSphere({ 0.f, 20.f, 0.f }, 1.f);
	CHECK(empty.empty(), "overlap sphere far away is empty");
}

static void TestCylinderRest()
{
	std::printf("[cylinder on plane]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;

	PhysicalCylinder cylinder(0.5f, 1.f);
	Place(cylinder, { 120.f, 3.f, 0.f });

	StepSeconds(engine, 3.f);

	CHECK_NEAR(cylinder.GetTransform().GetWorldPosition().y, 0.5f, 0.15f, "cylinder rests on its flat side at half height");
}

static void TestParentedTransformWriteBack()
{
	std::printf("[parented actor write-back]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalPlane ground;

	OvMaths::FTransform parent(FVector3(5.f, 0.f, 0.f));
	OvMaths::FTransform child(FVector3(0.f, 3.f, 0.f));
	child.SetParent(parent);

	PhysicalSphere sphere(child, 0.5f);

	StepSeconds(engine, 3.f);

	CHECK_NEAR(child.GetWorldPosition().x, 5.f, 0.15f, "child keeps parent offset (world-space write-back)");
	CHECK_NEAR(child.GetWorldPosition().y, 0.5f, 0.15f, "child rests on the ground plane");
}

static void TestRecreatePreservesSettings()
{
	std::printf("[body recreation preserves settings]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere sphere(0.5f);
	sphere.SetFriction(0.9f);
	sphere.SetBounciness(0.7f);
	sphere.SetLinearDamping(0.3f);
	sphere.SetAngularDamping(0.4f);
	sphere.SetGravityScale(2.f);
	sphere.SetCollisionDetectionMode(PhysicalObject::ECollisionDetectionMode::CONTINUOUS);
	sphere.SetCollisionGroup(8);
	sphere.SetCollisionMask(42);
	Place(sphere, { 140.f, 3.f, 0.f });

	sphere.SetRadius(0.8f); // recreates the Bullet body

	CHECK_NEAR(sphere.GetFriction(), 0.9f, 1e-6f, "friction preserved across recreation");
	CHECK_NEAR(sphere.GetBounciness(), 0.7f, 1e-6f, "bounciness preserved across recreation");
	CHECK_NEAR(sphere.GetLinearDamping(), 0.3f, 1e-6f, "linear damping preserved across recreation");
	CHECK_NEAR(sphere.GetAngularDamping(), 0.4f, 1e-6f, "angular damping preserved across recreation");
	CHECK_NEAR(sphere.GetGravityScale(), 2.f, 1e-6f, "gravity scale preserved across recreation");
	CHECK(sphere.GetCollisionDetectionMode() == PhysicalObject::ECollisionDetectionMode::CONTINUOUS,
		"CCD mode preserved across recreation");
	CHECK(sphere.GetCollisionGroup() == 8, "collision group preserved across recreation");
	CHECK(sphere.GetCollisionMask() == 42, "collision mask preserved across recreation");
}

static void TestContinuousCollisionDetection()
{
	std::printf("[continuous collision detection]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalBox wall({ 0.05f, 5.f, 5.f });
	wall.SetMass(0.f);
	Place(wall, { 0.f, 0.f, 0.f });

	PhysicalSphere bulletSphere(0.2f);
	bulletSphere.SetGravityScale(0.f);
	bulletSphere.SetCollisionDetectionMode(PhysicalObject::ECollisionDetectionMode::CONTINUOUS);
	bulletSphere.SetLinearVelocity({ 60.f, 0.f, 0.f });
	Place(bulletSphere, { -3.f, 0.f, 0.f });

	StepSeconds(engine, 1.f);

	const float x = bulletSphere.GetTransform().GetWorldPosition().x;
	CHECK(x < 1.f, "fast sphere does not tunnel through the thin wall (CCD)");
}

static void TestInvalidDimensionsAreSanitized()
{
	std::printf("[invalid dimensions sanitized]\n");
	PhysicsEngine& engine = MakeEngine();

	PhysicalSphere sphere(0.f);
	CHECK(sphere.GetRadius() > 0.f, "zero sphere radius is clamped to a valid size");

	PhysicalBox box({ 0.f, -1.f, 0.5f });
	const FVector3 size = box.GetSize();
	CHECK(size.x > 0.f && size.y > 0.f && size.z > 0.f, "box size components are clamped to valid sizes");

	StepSeconds(engine, 0.2f); // must not crash the solver
	CHECK(true, "simulation survives sanitized shapes");
}

int main()
{
	TestFallRestSleepAndWake();
	TestFixedStepAccumulation();
	TestTriggerPassThrough();
	TestBothTriggersNotify();
	TestDestroyInsideHandler();
	TestKinematicCarry();
	TestMassZeroAndGravityScale();
	TestDamping();
	TestRaycastEnriched();
	TestSphereCastAndOverlap();
	TestCylinderRest();
	TestParentedTransformWriteBack();
	TestRecreatePreservesSettings();
	TestContinuousCollisionDetection();
	TestInvalidDimensionsAreSanitized();

	std::printf("\n%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
