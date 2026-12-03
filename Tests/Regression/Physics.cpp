#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalBox.h>
#include <cassert>
#include <cmath>
#include <limits>
#include <memory>

int main()
{
	using OvPhysics::Core::PhysicsEngine;
	{
		PhysicsEngine engine({});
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
		PhysicsEngine engine({});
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
		PhysicsEngine engine({});
		survivor = std::make_unique<OvPhysics::Entities::PhysicalBox>();
	}
	survivor.reset();
	// A subsequent engine must not call callbacks belonging to the old engine.
	{
		PhysicsEngine engine({});
		OvPhysics::Entities::PhysicalBox box;
		engine.Update(PhysicsEngine::FixedTimeStep);
	}
}
