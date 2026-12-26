/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

/*
* Headless regression test of the OvPhysics (PhysX) integration:
* 1. capsules are aligned along Y
* 2. the simulation uses a fixed time step with an accumulator, so it does not depend on the
*    frame rate (a call can simulate 0, 1 or several fixed steps)
* 3. the scale of a physical object survives a body recreation (kinematic / mass changes)
* 4. disabling an object inside a trigger sends TriggerStop and stops the ghost TriggerStay
* 5. raycast results are ordered by distance, with no arbitrary hit limit
* 6. physical objects attached to a parented transform are simulated in world space
*
* It is meant to be built and run by Tests/Physics/run.sh, which also builds the PhysX SDK.
*/
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <deque>

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Entities/PhysicalBox.h>
#include <OvPhysics/Entities/PhysicalCapsule.h>

using namespace OvPhysics;
using namespace OvMaths;

namespace
{
	int g_failures = 0;

	void Check(bool p_condition, const std::string& p_label)
	{
		std::cout << (p_condition ? "[ ok ] " : "[FAIL] ") << p_label << "\n";
		if (!p_condition)
			++g_failures;
	}

	bool NearlyEqual(float p_a, float p_b, float p_epsilon = 1e-3f)
	{
		return std::abs(p_a - p_b) <= p_epsilon;
	}

	constexpr float kStep = 1.0f / 60.0f;
}

int main()
{
	Core::PhysicsEngine engine({});

	/* ---------------------------------------------------------------- 1. capsule */
	std::cout << "capsule\n";
	{
		FTransform capsuleTransform(FVector3(0.0f, 0.0f, 0.0f));
		Entities::PhysicalCapsule capsule(capsuleTransform, 0.5f, 2.0f); // radius 0.5, cylinder height 2
		capsule.SetMass(0.0f);                                           // static

		engine.Update(kStep);

		/* A Y aligned capsule is only 0.5 wide on X (surface at x=0.5, distance 4.5).
		 * An X aligned capsule would be 3 units long (surface at x=1.5, distance 3.5). */
		auto sideHit = engine.Raycast({ 5.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 4.0f);
		Check(!sideHit.has_value(), "a 4.0 long ray from the side does not reach the capsule");

		/* The capsule is 1.5 tall on Y (surface at y=1.5, distance 3.5) */
		auto topHit = engine.Raycast({ 0.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 4.0f);
		Check(topHit.has_value() && topHit->FirstResultObject == &capsule, "a 4.0 long ray from the top hits the capsule");
	}

	/* ---------------------------------------------------------------- 5. raycast */
	std::cout << "\nraycast\n";
	{
		std::deque<FTransform> transforms;
		std::deque<Entities::PhysicalBox> boxes;

		for (int i = 1; i <= 3; ++i)
		{
			transforms.emplace_back(FVector3(static_cast<float>(i), 0.0f, -50.0f));
			boxes.emplace_back(transforms.back(), FVector3(0.1f, 0.1f, 0.1f));
			boxes.back().SetMass(0.0f);
		}

		engine.Update(kStep);

		auto hit = engine.Raycast({ 0.0f, 0.0f, -50.0f }, { 1.0f, 0.0f, 0.0f }, 10.0f);
		Check(hit.has_value(), "the ray hits the boxes");
		Check(hit.has_value() && hit->FirstResultObject == &boxes.front(), "FirstResultObject is the closest box");
		Check(hit.has_value() && hit->ResultObjects.size() == 3, "every box is reported");
	}

	/* ---------------------------------------------------------------- 3. scale */
	std::cout << "\nscale\n";
	{
		FTransform boxTransform(FVector3(-50.0f, 0.0f, 0.0f));
		boxTransform.SetLocalScale({ 2.0f, 2.0f, 2.0f });

		Entities::PhysicalBox box(boxTransform, FVector3(0.5f, 0.5f, 0.5f)); // half extents 1 once scaled
		box.SetMass(0.0f);

		engine.Update(kStep);

		auto beforeToggle = engine.Raycast({ -45.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 4.05f);
		Check(beforeToggle.has_value() && beforeToggle->FirstResultObject == &box, "the box is scaled at creation");

		box.SetKinematic(true);
		box.SetKinematic(false);
		engine.Update(kStep);

		auto afterToggle = engine.Raycast({ -45.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 4.05f);
		Check(afterToggle.has_value() && afterToggle->FirstResultObject == &box, "recreating the body keeps the scale (kinematic)");

		box.SetMass(5.0f);
		box.SetMass(0.0f);
		engine.Update(kStep);

		auto afterMassToggle = engine.Raycast({ -45.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, 4.05f);
		Check(afterMassToggle.has_value() && afterMassToggle->FirstResultObject == &box, "recreating the body keeps the scale (mass)");
	}

	/* ---------------------------------------------------------------- 4. triggers */
	std::cout << "\ntriggers\n";
	{
		FTransform triggerTransform(FVector3(20.0f, 0.0f, 0.0f));
		Entities::PhysicalBox trigger(triggerTransform, FVector3(1.0f, 1.0f, 1.0f));
		trigger.SetMass(0.0f);
		trigger.SetTrigger(true);

		/* The visitor has to be dynamic: PhysX does not create pairs between two static actors */
		FTransform visitorTransform(FVector3(20.0f, 0.0f, 0.0f));
		Entities::PhysicalBox visitor(visitorTransform, FVector3(0.2f, 0.2f, 0.2f));

		int startCount = 0, stayCount = 0, stopCount = 0;
		trigger.TriggerStartEvent += [&startCount](Entities::PhysicalObject&) { ++startCount; };
		trigger.TriggerStayEvent += [&stayCount](Entities::PhysicalObject&) { ++stayCount; };
		trigger.TriggerStopEvent += [&stopCount](Entities::PhysicalObject&) { ++stopCount; };

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(startCount == 1, "TriggerStart is sent once");
		Check(stayCount > 0, "TriggerStay is sent while the visitor is inside");

		visitor.SetEnabled(false);

		Check(stopCount == 1, "disabling the visitor sends TriggerStop");

		const int stayCountAtDisable = stayCount;
		for (int i = 0; i < 10; ++i)
			engine.Update(kStep);

		Check(stayCount == stayCountAtDisable, "disabling the visitor stops the ghost TriggerStay");
		Check(stopCount == 1, "TriggerStop is not repeated");
	}

	/* ---------------------------------------------------------------- 2. fixed step */
	std::cout << "\nfixed step\n";
	{
		Check(engine.Update(kStep) == 1, "one frame of 1/60 simulates exactly one step");
		Check(engine.Update(kStep * 0.5f) == 0, "half a step does not simulate anything");

		unsigned int halfFrameSteps = engine.Update(kStep * 0.5f);
		Check(halfFrameSteps == 1, "the second half of a step simulates one step");

		unsigned int fiveSteps = 0;
		for (int i = 0; i < 10; ++i)
			fiveSteps += engine.Update(kStep * 0.5f);
		Check(fiveSteps == 5, "ten frames of 1/120 simulate five steps");

		Check(engine.Update(0.5f) == 8, "a 0.5s frame is capped to maxSubSteps (8)");

		/* Frame rate independence: the same total time must give the same result */
		auto simulateFall = [&engine](const std::string& p_label, float p_frameTime, int p_frameCount)
		{
			FTransform transform(FVector3(500.0f, 100.0f, 0.0f));
			Entities::PhysicalBox box(transform, FVector3(0.2f, 0.2f, 0.2f));

			unsigned int steps = 0;
			for (int i = 0; i < p_frameCount; ++i)
				steps += engine.Update(p_frameTime);

			const float y = box.GetTransform().GetWorldPosition().y;
			std::cout << "  " << p_label << ": " << steps << " steps, y=" << y << "\n";
			return std::make_pair(steps, y);
		};

		engine.Update(0.5f); // drain the accumulator

		const auto fps60 = simulateFall("60 fps ", kStep, 60);
		const auto fps30 = simulateFall("30 fps ", kStep * 2.0f, 30);
		const auto fps120 = simulateFall("120 fps", kStep * 0.5f, 120);

		Check(fps60.first == 60 && fps30.first == 60 && fps120.first == 60, "one second of gameplay always runs 60 steps");
		Check(NearlyEqual(fps60.second, fps30.second, 1e-3f) && NearlyEqual(fps60.second, fps120.second, 1e-3f), "the fall is identical whatever the frame rate");
	}

	/* ---------------------------------------------------------------- 6. parent */
	std::cout << "\nparented object\n";
	{
		FTransform parent(FVector3(0.0f, 10.0f, 0.0f));
		FTransform child;
		child.SetParent(parent);

		Entities::PhysicalBox box(child, FVector3(0.2f, 0.2f, 0.2f));

		const float startY = child.GetWorldPosition().y;

		for (int i = 0; i < 10; ++i)
			engine.Update(kStep);

		const float endY = child.GetWorldPosition().y;
		const float localY = child.GetLocalPosition().y;

		std::cout << "  world y: " << startY << " -> " << endY << " (local " << localY << ")\n";

		Check(NearlyEqual(startY, 10.0f), "the child starts at the world position of its parent");
		Check(endY < startY && endY > 9.5f, "the child falls from its world position");
		Check(NearlyEqual(localY, endY - 10.0f, 0.01f), "the local position stays relative to the parent");
	}

	/* ---------------------------------------------------------------- 5b. hit limit */
	std::cout << "\nraycast hit limit\n";
	{
		std::deque<FTransform> transforms;
		std::deque<Entities::PhysicalBox> boxes;

		for (int i = 0; i < 24; ++i)
		{
			transforms.emplace_back(FVector3(200.0f + static_cast<float>(i) * 0.25f, 0.0f, 0.0f));
			boxes.emplace_back(transforms.back(), FVector3(0.05f, 0.05f, 0.05f));
			boxes.back().SetMass(0.0f);
		}

		engine.Update(kStep);

		auto hit = engine.Raycast({ 199.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, 20.0f);
		Check(hit.has_value() && hit->ResultObjects.size() == 24,
			"more than 16 hits are reported (" + std::to_string(hit ? hit->ResultObjects.size() : 0) + ")");
	}

	std::cout << "\n" << (g_failures == 0 ? "all checks passed" : std::to_string(g_failures) + " check(s) failed") << "\n";

	return g_failures == 0 ? 0 : 1;
}
