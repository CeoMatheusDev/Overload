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
