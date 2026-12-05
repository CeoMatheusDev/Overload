#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalBox.h>
#include <OvPhysics/Entities/PhysicalCapsule.h>
#include <OvPhysics/Entities/PhysicalSphere.h>
#include <cstdio>
#include <initializer_list>
#include <cassert>
#include <cmath>
#include <limits>
#include <memory>

using OvPhysics::Core::PhysicsEngine;
using OvPhysics::Settings::EPhysicsBackend;
using namespace OvPhysics::Entities;

static void Run(EPhysicsBackend p_backend)
{
	const OvPhysics::Settings::PhysicsSettings settings{ {0.0f, -9.81f, 0.0f}, p_backend };
	auto simulate = [](PhysicsEngine& p_engine, int p_steps) { for (int i = 0; i < p_steps; ++i) p_engine.Update(PhysicsEngine::FixedTimeStep); };
	{
		PhysicsEngine engine(settings);
		unsigned calls = 0;
		auto update = [&](float step) { ++calls; assert(step == PhysicsEngine::FixedTimeStep); };
		assert(!engine.Update(PhysicsEngine::FixedTimeStep / 2, update));
		assert(engine.Update(PhysicsEngine::FixedTimeStep / 2, update));
		assert(calls == 1);
		assert(engine.Update(PhysicsEngine::FixedTimeStep * 3, update));
		assert(calls == 4);
		assert(!engine.Update(std::numeric_limits<float>::quiet_NaN(), update));
		assert(engine.Update(10.0f, update));
		assert(calls == 14);
		OvPhysics::Entities::PhysicalBox box;
		engine.Update(PhysicsEngine::FixedTimeStep, update);
	}
	// Real gravity, collision callbacks, and raycasts in a Bullet world.
	{
		PhysicsEngine engine(settings);
		OvMaths::FTransform floorTransform(OvMaths::FVector3{0.0f, -0.5f, 0.0f});
		OvMaths::FTransform boxTransform(OvMaths::FVector3{0.0f, 3.0f, 0.0f});
		OvPhysics::Entities::PhysicalBox floor(floorTransform, {10.0f, 0.5f, 10.0f});
		OvPhysics::Entities::PhysicalBox box(boxTransform);
		floor.SetKinematic(true);
		unsigned starts = 0, stays = 0, stops = 0;
		box.CollisionStartEvent += [&](auto&) { ++starts; };
		box.CollisionStayEvent += [&](auto&) { ++stays; };
		box.CollisionStopEvent += [&](auto&) { ++stops; };
		for (int i = 0; i < 180; ++i) engine.Update(PhysicsEngine::FixedTimeStep);
		assert(boxTransform.GetWorldPosition().y > 0.35f && boxTransform.GetWorldPosition().y < 0.7f);
		assert(starts == 1 && stays > 1 && stops == 0);
		auto hit = engine.Raycast({0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 20.0f);
		assert(hit && hit->FirstResultObject == &box);
		box.SetEnabled(false);
		engine.Update(PhysicsEngine::FixedTimeStep);
		assert(stops == 1);
		hit = engine.Raycast({0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 20.0f);
		assert(hit && hit->FirstResultObject == &floor);
	}
	// Objects can outlive a world; their destruction must not call a dead engine.
	std::unique_ptr<OvPhysics::Entities::PhysicalBox> survivor;
	{
		PhysicsEngine engine(settings);
		survivor = std::make_unique<OvPhysics::Entities::PhysicalBox>();
	}
	survivor.reset();
	// A subsequent engine must not call callbacks belonging to the old engine.
	{
		PhysicsEngine engine(settings);
		OvPhysics::Entities::PhysicalBox box;
		engine.Update(PhysicsEngine::FixedTimeStep);
	}
	// Triggers report events without stopping the falling object.
	{
		PhysicsEngine engine(settings);
		OvMaths::FTransform zoneTransform(OvMaths::FVector3{0.0f, 0.0f, 0.0f});
		OvMaths::FTransform ballTransform(OvMaths::FVector3{0.0f, 4.0f, 0.0f});
		PhysicalBox zone(zoneTransform, {2.0f, 0.5f, 2.0f});
		zone.SetKinematic(true);
		zone.SetTrigger(true);
		PhysicalSphere ball(ballTransform, 0.5f);
		unsigned starts = 0, stays = 0, stops = 0, collisions = 0;
		zone.TriggerStartEvent += [&](auto&) { ++starts; };
		zone.TriggerStayEvent += [&](auto&) { ++stays; };
		zone.TriggerStopEvent += [&](auto&) { ++stops; };
		ball.CollisionStartEvent += [&](auto&) { ++collisions; };
		simulate(engine, 180);
		assert(starts == 1 && stays > 1 && stops == 1 && collisions == 0);
		assert(ballTransform.GetWorldPosition().y < -2.0f);
	}
	// Destroying an object in contact must not leave events pointing at it.
	{
		PhysicsEngine engine(settings);
		OvMaths::FTransform floorTransform(OvMaths::FVector3{0.0f, -0.5f, 0.0f});
		OvMaths::FTransform boxTransform(OvMaths::FVector3{0.0f, 0.6f, 0.0f});
		PhysicalBox floor(floorTransform, {10.0f, 0.5f, 10.0f});
		floor.SetKinematic(true);
		unsigned stops = 0;
		floor.CollisionStopEvent += [&](auto&) { ++stops; };
		auto box = std::make_unique<PhysicalBox>(boxTransform);
		simulate(engine, 60);
		box.reset();
		simulate(engine, 10);
		assert(stops == 0);
		assert(!engine.Raycast({0.0f, 10.0f, 0.0f}, {0.0f, -1.0f, 0.0f}, 5.0f));
	}
	// Capsules stand upright, and recreating a body keeps its settings.
	{
		PhysicsEngine engine(settings);
		OvMaths::FTransform floorTransform(OvMaths::FVector3{0.0f, -0.5f, 0.0f});
		OvMaths::FTransform capsuleTransform(OvMaths::FVector3{0.0f, 2.0f, 0.0f});
		PhysicalBox floor(floorTransform, {10.0f, 0.5f, 10.0f});
		floor.SetKinematic(true);
		PhysicalCapsule capsule(capsuleTransform, 0.5f, 2.0f);
		capsule.SetAngularFactor({0.0f, 0.0f, 0.0f});
		capsule.SetFriction(0.25f);
		capsule.SetBounciness(0.0f);
		simulate(engine, 180);
		const float y = capsuleTransform.GetWorldPosition().y;
		assert(y > 1.35f && y < 1.65f);
		capsule.SetRadius(0.6f);
		assert(std::abs(capsule.GetFriction() - 0.25f) < 0.001f);
		assert(capsule.GetAngularFactor() == OvMaths::FVector3::Zero);
	}
	// Forces, velocities, and a zero linear factor.
	{
		PhysicsEngine engine({ {0.0f, 0.0f, 0.0f}, p_backend });
		OvMaths::FTransform transform;
		PhysicalBox box(transform);
		box.SetLinearFactor({1.0f, 0.0f, 1.0f});
		box.AddImpulse({2.0f, 2.0f, 0.0f});
		simulate(engine, 30);
		assert(transform.GetWorldPosition().x > 0.5f && std::abs(transform.GetWorldPosition().y) < 0.001f);
		box.SetKinematic(true);
		box.AddForce({1.0f, 0.0f, 0.0f});
		simulate(engine, 5);
	}
}

int main()
{
	for (auto backend : { EPhysicsBackend::BULLET
#if defined(OVPHYSICS_PHYSX)
		, EPhysicsBackend::PHYSX
#endif
	})
	{
		Run(backend);
		std::printf("backend %d ok\n", static_cast<int>(backend));
	}
}
