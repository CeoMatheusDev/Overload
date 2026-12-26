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
* 7. collision layers filter the collisions (SimulationFilterData + collision matrix)
* 8. triangle mesh and convex hull colliders are cooked from CPU geometry
* 9. the character controller (PhysX CCT) walks, falls, jumps and respects the collision layers
* 10. joints (Distance/Fixed/Revolute) link two bodies, apply their limits and survive body changes
* 11. a physical object can own additional shapes (compound colliders), scaled with its transform
* 12. collision events carry the contact point, normal and impulse
* 13. overlapping triggers are detected by the engine (PhysX never pairs two trigger shapes)
* 14. a trigger listener can create, disable or destroy physical objects without corrupting the
*     engine state (the events are dispatched out of the iteration)
* 15. a character controller is invisible to the simulation: the dynamic bodies pass through it
* 16. a triangle mesh cannot be a trigger (PhysX restriction), and asking for one does not
*     remove the collisions of the mesh
* 17. a character controller activates the triggers it overlaps (Detected by the engine with an
*     overlap query, since PhysX never simulates the pairs of a character), following the
*     collision layers
*
* It is meant to be built and run by Tests/Physics/run.sh, which also builds the PhysX SDK.
*/
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <deque>
#include <vector>

#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvPhysics/Settings/CharacterControllerSettings.h>
#include <OvPhysics/Settings/JointSettings.h>
#include <OvPhysics/Settings/ShapeSettings.h>
#include <OvPhysics/Entities/ContactInfo.h>
#include <OvPhysics/Entities/PhysicalBox.h>
#include <OvPhysics/Entities/PhysicalCapsule.h>
#include <OvPhysics/Entities/PhysicalConvex.h>
#include <OvPhysics/Entities/CharacterController.h>
#include <OvPhysics/Entities/Joint.h>
#include <OvPhysics/Entities/PhysicalMesh.h>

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

	/* ---------------------------------------------------------------- 4b. trigger re-entrancy */
	std::cout << "\ntrigger re-entrancy\n";
	{
		/* Two overlapping triggers (Detected by the engine itself, see section 13) */
		FTransform firstTransform(FVector3(40.0f, 0.0f, 0.0f));
		Entities::PhysicalBox firstTrigger(firstTransform, FVector3(1.0f, 1.0f, 1.0f));
		firstTrigger.SetMass(0.0f);
		firstTrigger.SetTrigger(true);

		FTransform secondTransform(FVector3(41.0f, 0.0f, 0.0f));
		Entities::PhysicalBox secondTrigger(secondTransform, FVector3(1.0f, 1.0f, 1.0f));
		secondTrigger.SetMass(0.0f);
		secondTrigger.SetTrigger(true);

		std::deque<FTransform> spawnedTransforms;
		std::deque<Entities::PhysicalBox> spawnedObjects;

		int firstStarts = 0, firstStays = 0, secondStops = 0;
		bool mutated = false;

		secondTrigger.TriggerStopEvent += [&secondStops](Entities::PhysicalObject&) { ++secondStops; };
		firstTrigger.TriggerStayEvent += [&firstStays](Entities::PhysicalObject&) { ++firstStays; };

		firstTrigger.TriggerStartEvent += [&](Entities::PhysicalObject&)
		{
			++firstStarts;

			if (!mutated)
			{
				mutated = true;

				/* Creating a physical object reallocates the list the engine is iterating */
				spawnedTransforms.emplace_back(FVector3(45.0f, 5.0f, 0.0f));
				spawnedObjects.emplace_back(spawnedTransforms.back(), FVector3(0.2f, 0.2f, 0.2f));

				/* Disabling an object erases the trigger pairs while they are being reported */
				secondTrigger.SetEnabled(false);
			}
		};

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(firstStarts == 1, "a trigger listener is invoked once even when it mutates the scene");
		Check(mutated && !secondTrigger.IsEnabled(), "a trigger listener can disable another physical object");
		Check(secondStops == 1, "disabling a trigger from a listener sends a single TriggerStop");
		Check(spawnedObjects.size() == 1, "a trigger listener can create a physical object");

		const int staysAfterMutation = firstStays;

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(firstStays == staysAfterMutation, "no ghost TriggerStay survives a trigger listener mutation");

		/* A trigger listener collecting an item (The trigger disables the object it overlaps) */
		FTransform collectorTransform(FVector3(50.0f, 0.0f, 0.0f));
		Entities::PhysicalBox collector(collectorTransform, FVector3(1.0f, 1.0f, 1.0f));
		collector.SetMass(0.0f);
		collector.SetTrigger(true);

		FTransform itemTransform(FVector3(50.0f, 0.0f, 0.0f));
		Entities::PhysicalBox item(itemTransform, FVector3(0.2f, 0.2f, 0.2f));

		int collectorStarts = 0, collectorStays = 0, collectorStops = 0;
		bool collected = false;
		std::string sequence;

		collector.TriggerStartEvent += [&](Entities::PhysicalObject& p_other)
		{
			++collectorStarts;
			sequence += 'S';

			if (!collected)
			{
				collected = true;
				p_other.SetEnabled(false); // The item is collected, the pair is erased while reported
			}
		};
		collector.TriggerStayEvent += [&collectorStays, &sequence](Entities::PhysicalObject&) { ++collectorStays; sequence += 'T'; };
		collector.TriggerStopEvent += [&collectorStops, &sequence](Entities::PhysicalObject&) { ++collectorStops; sequence += 'P'; };

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		std::cout << "  collector starts=" << collectorStarts << " stays=" << collectorStays << " stops=" << collectorStops << "\n";

		Check(collectorStarts == 1, "a trigger listener is invoked once when it disables the object it overlaps");
		Check(collected && !item.IsEnabled(), "a trigger listener can disable the object it overlaps");
		Check(collectorStops == 1, "collecting an item inside TriggerStart reports TriggerStop");
		Check(collectorStays == 0, "a collected item does not send TriggerStay anymore");
		Check(sequence == "SP", "the only events of a collected item are its start and its stop");

		const int staysAfterCollection = collectorStays;

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(collectorStays == staysAfterCollection, "a collected item does not revive its TriggerStay");

		/* A trigger listener destroying another physical object */
		std::deque<FTransform> doomedTransforms;
		std::deque<Entities::PhysicalBox> doomedObjects;

		doomedTransforms.emplace_back(FVector3(60.0f, 20.0f, 0.0f));
		doomedObjects.emplace_back(doomedTransforms.back(), FVector3(0.2f, 0.2f, 0.2f));

		FTransform destroyerTransform(FVector3(70.0f, 0.0f, 0.0f));
		Entities::PhysicalBox destroyer(destroyerTransform, FVector3(1.0f, 1.0f, 1.0f));
		destroyer.SetMass(0.0f);
		destroyer.SetTrigger(true);

		FTransform destroyerVisitorTransform(FVector3(70.0f, 0.0f, 0.0f));
		Entities::PhysicalBox destroyerVisitor(destroyerVisitorTransform, FVector3(0.2f, 0.2f, 0.2f));

		int destroyerStarts = 0, destroyerStops = 0;
		bool destroyed = false;

		destroyer.TriggerStartEvent += [&](Entities::PhysicalObject&)
		{
			++destroyerStarts;

			if (!destroyed)
			{
				destroyed = true;
				doomedObjects.clear(); // Destroys a physical object from a listener
			}
		};
		destroyer.TriggerStopEvent += [&destroyerStops](Entities::PhysicalObject&) { ++destroyerStops; };

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(destroyerStarts == 1, "a trigger listener is invoked once when it destroys another object");
		Check(destroyed, "a trigger listener can destroy a physical object");

		/* The bookkeeping still works after the destruction */
		destroyerVisitor.SetEnabled(false);
		Check(destroyerStops == 1, "destroying a physical object from a listener keeps the trigger bookkeeping intact");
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

		/* The frequency can be changed at runtime (project settings) */
		engine.SetFixedTimeStep(1.0f / 30.0f);
		Check(engine.Update(1.0f / 30.0f) == 1, "the fixed time step can be changed at runtime");
		Check(engine.Update(1.0f / 60.0f) == 0, "half a step of the new frequency does not simulate anything");
		engine.SetFixedTimeStep(kStep);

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

	/* ---------------------------------------------------------------- 7. collision layers */
	std::cout << "\ncollision layers\n";
	{
		using OvPhysics::Settings::CollisionMatrix;

		CollisionMatrix matrix;
		Check(matrix.IsCollisionEnabled(0, 0) && matrix.IsCollisionEnabled(3, 17), "the default matrix lets every layer collide");

		matrix.SetCollisionEnabled(1, 2, false);
		Check(!matrix.IsCollisionEnabled(1, 2) && !matrix.IsCollisionEnabled(2, 1), "the matrix is symmetric");

		Check(CollisionMatrix::FromString(matrix.ToString()) == matrix, "the matrix survives a serialization round trip");
		Check(CollisionMatrix::FromString("not a matrix") == CollisionMatrix{}, "an invalid matrix falls back to the default one");

		/* Layer 1 is a floor, layer 4 has been disabled against it before any body exists */
		FTransform floorTransform(FVector3(300.0f, 0.0f, 0.0f));
		Entities::PhysicalBox floorBox(floorTransform, FVector3(1.0f, 0.1f, 1.0f));
		floorBox.SetMass(0.0f);
		floorBox.SetLayer(1);

		engine.SetLayerCollision(1, 2, false);
		engine.SetLayerCollision(1, 4, false);

		FTransform fallThroughTransform(FVector3(300.0f, 3.0f, 0.0f));
		Entities::PhysicalBox fallThrough(fallThroughTransform, FVector3(0.1f, 0.1f, 0.1f));
		fallThrough.SetLayer(2);

		for (int i = 0; i < 120; ++i)
			engine.Update(kStep);

		Check(fallThrough.GetTransform().GetWorldPosition().y < 0.0f, "a body falls through a layer it does not collide with");

		/* Layer 2 is enabled again: a new body has to land on the floor */
		engine.SetLayerCollision(1, 2, true);

		FTransform landingTransform(FVector3(300.0f, 3.0f, 0.0f));
		Entities::PhysicalBox landing(landingTransform, FVector3(0.1f, 0.1f, 0.1f));
		landing.SetLayer(2);

		for (int i = 0; i < 120; ++i)
			engine.Update(kStep);

		const float landingY = landing.GetTransform().GetWorldPosition().y;
		std::cout << "  resting y=" << landingY << "\n";

		Check(landingY > 0.15f, "a body lands on a layer it collides with");

		/* Changing the layer of a resting body has to update the pair immediately */
		landing.SetLayer(4);

		for (int i = 0; i < 60; ++i)
			engine.Update(kStep);

		Check(landing.GetTransform().GetWorldPosition().y < 0.0f, "changing the layer at runtime updates the collisions");

		/* Raycasts are not affected by the collision layers */
		auto floorHit = engine.Raycast({ 300.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 20.0f);
		Check(floorHit.has_value() && floorHit->FirstResultObject == &floorBox, "raycasts still hit every layer");

		/* Triggers respect the layers as well */
		FTransform layerTriggerTransform(FVector3(400.0f, 0.0f, 0.0f));
		Entities::PhysicalBox layerTrigger(layerTriggerTransform, FVector3(1.0f, 1.0f, 1.0f));
		layerTrigger.SetMass(0.0f);
		layerTrigger.SetTrigger(true);
		layerTrigger.SetLayer(5);

		int layerTriggerStarts = 0;
		layerTrigger.TriggerStartEvent += [&layerTriggerStarts](Entities::PhysicalObject&) { ++layerTriggerStarts; };

		FTransform layerVisitorTransform(FVector3(400.0f, 0.0f, 0.0f));
		Entities::PhysicalBox layerVisitor(layerVisitorTransform, FVector3(0.2f, 0.2f, 0.2f));
		layerVisitor.SetLayer(6);

		engine.SetLayerCollision(5, 6, false);

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(layerTriggerStarts == 0, "a trigger ignores a layer it does not collide with");

		engine.SetLayerCollision(5, 6, true);

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(layerTriggerStarts == 1, "a trigger detects a layer it collides with");
	}

	/* ---------------------------------------------------------------- 8. cooked meshes */
	std::cout << "\nmesh and convex colliders\n";
	{
		/* A flat ground made of two triangles, facing +Y */
		const std::vector<FVector3> groundVertices{
			{ -2.0f, 0.0f, -2.0f },
			{  2.0f, 0.0f, -2.0f },
			{  2.0f, 0.0f,  2.0f },
			{ -2.0f, 0.0f,  2.0f }
		};

		const std::vector<std::uint32_t> groundIndices{ 0, 2, 1, 0, 3, 2 };

		{
			FTransform groundTransform(FVector3(500.0f, 0.0f, 0.0f));
			Entities::PhysicalMesh ground(groundTransform, groundVertices, groundIndices);

			Check(ground.HasMesh(), "a triangle mesh is cooked from vertices and indices");
			Check(ground.GetTriangleCount() == 2, "the cooked mesh reports its triangle count");

			/* PhysX does not support dynamic triangle meshes */
			ground.SetMass(10.0f);
			Check(ground.IsStatic(), "a triangle mesh collider is always static, whatever its mass");

			engine.Update(kStep);

			FTransform boxTransform(FVector3(500.0f, 3.0f, 0.0f));
			Entities::PhysicalBox box(boxTransform, FVector3(0.2f, 0.2f, 0.2f));

			for (int i = 0; i < 180; ++i)
				engine.Update(kStep);

			const float restingY = box.GetTransform().GetWorldPosition().y;
			std::cout << "  resting y on the mesh=" << restingY << "\n";
			Check(restingY > 0.15f && restingY < 0.25f, "a dynamic body lands on a triangle mesh collider");

			/* The mesh is scaled through a PxMeshScale, so the collision geometry follows the transform */
			groundTransform.SetLocalScale({ 2.0f, 1.0f, 2.0f });
			engine.Update(kStep);

			auto insideScaledMesh = engine.Raycast({ 500.0f + 3.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 20.0f);
			Check(insideScaledMesh.has_value(), "the collision mesh is scaled with the transform");

			auto outsideScaledMesh = engine.Raycast({ 500.0f + 5.0f, 5.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 20.0f);
			Check(!outsideScaledMesh.has_value(), "the scaled collision mesh keeps its original bounds");
		}

		{
			/* A collider created without geometry has to be able to get one later */
			FTransform lateTransform(FVector3(600.0f, 0.0f, 0.0f));
			Entities::PhysicalMesh lateMesh(lateTransform);

			Check(!lateMesh.HasMesh(), "a mesh collider can be created without geometry");
			Check(lateMesh.IsStatic(), "a mesh collider without geometry is still static");

			lateMesh.SetMesh(groundVertices, groundIndices);
			Check(lateMesh.HasMesh(), "a mesh collider receives its geometry later");

			engine.Update(kStep);

			FTransform boxTransform(FVector3(600.0f, 3.0f, 0.0f));
			Entities::PhysicalBox box(boxTransform, FVector3(0.2f, 0.2f, 0.2f));

			for (int i = 0; i < 180; ++i)
				engine.Update(kStep);

			Check(box.GetTransform().GetWorldPosition().y > 0.15f, "a late cooked mesh collider is taken into account");
		}

		{
			/* Invalid geometry must not create a collider */
			FTransform invalidTransform(FVector3(700.0f, 0.0f, 0.0f));
			Entities::PhysicalMesh invalidMesh(invalidTransform);

			invalidMesh.SetMesh({}, {});
			Check(!invalidMesh.HasMesh(), "an empty geometry is not cooked");

			invalidMesh.SetMesh(groundVertices, { 0, 1, 42 });
			Check(!invalidMesh.HasMesh(), "out of range indices are not cooked");
		}

		{
			/* A convex hull is dynamic: the 8 corners of a box are enough to cook it */
			std::vector<FVector3> corners;

			for (int x = -1; x <= 1; x += 2)
				for (int y = -1; y <= 1; y += 2)
					for (int z = -1; z <= 1; z += 2)
						corners.emplace_back(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));

			FTransform floorTransform(FVector3(800.0f, 0.0f, 0.0f));
			Entities::PhysicalBox floorBox(floorTransform, FVector3(5.0f, 0.1f, 5.0f));
			floorBox.SetMass(0.0f);

			FTransform convexTransform(FVector3(800.0f, 4.0f, 0.0f));
			Entities::PhysicalConvex convex(convexTransform, corners);
			convex.SetMass(1.0f);

			Check(convex.HasMesh(), "a convex mesh is cooked from points");
			Check(!convex.IsStatic(), "a convex collider can be dynamic");

			/* A cube hull is made of 6 quads, so 12 triangles, exposed for the wireframe */
			const auto hullTriangles = convex.GetHullTriangles();
			Check(hullTriangles.size() == 36, "the cooked hull can be read back as a triangle list (" + std::to_string(hullTriangles.size() / 3) + " triangles)");

			for (int i = 0; i < 240; ++i)
				engine.Update(kStep);

			const float convexY = convex.GetTransform().GetWorldPosition().y;
			std::cout << "  resting y of the convex hull=" << convexY << "\n";
			Check(convexY > 0.9f && convexY < 1.3f, "a dynamic convex hull lands on the floor");

			auto convexHit = engine.Raycast({ 800.0f, 10.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 20.0f);
			Check(convexHit.has_value() && convexHit->FirstResultObject == &convex, "raycasts hit the convex hull");
		}
	}

	/* ---------------------------------------------------------------- 9. character controller */
	std::cout << "\ncharacter controller\n";
	{
		constexpr float area = 1000.0f;

		FTransform floorTransform(FVector3(area, 0.0f, 0.0f));
		Entities::PhysicalBox floorBox(floorTransform, FVector3(5.0f, 0.1f, 5.0f));
		floorBox.SetMass(0.0f);
		floorBox.SetLayer(1);

		Settings::CharacterControllerSettings settings;
		settings.radius = 0.5f;
		settings.height = 1.0f;      // distance between the two sphere centers
		settings.stepOffset = 0.3f;
		settings.gravity = -9.81f;
		settings.jumpHeight = 1.0f;
		settings.speed = 5.0f;

		Entities::CharacterController controller(settings);
		controller.SetPosition({ area, 3.0f, 0.0f });

		engine.Update(kStep);

		for (int i = 0; i < 240; ++i)
		{
			controller.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		const float restingY = controller.GetPosition().y;
		std::cout << "  resting character y=" << restingY << "\n";

		Check(controller.IsGrounded(), "the character lands on the floor");
		/* Floor top (0.1) + radius (0.5) + half height (0.5) + contact offset (0.1) */
		Check(NearlyEqual(restingY, 1.2f, 0.05f), "the character rests at capsule height (floor top + radius + half height + contact offset)");

		Check(controller.Jump(), "a grounded character can jump");

		float highestY = restingY;

		for (int i = 0; i < 90; ++i)
		{
			controller.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
			highestY = std::max(highestY, controller.GetPosition().y);
		}

		std::cout << "  highest jump y=" << highestY << "\n";
		Check(highestY > restingY + 0.5f, "the jump raises the character");
		Check(controller.IsGrounded() && NearlyEqual(controller.GetPosition().y, restingY, 0.05f), "the character falls back to the floor");

		/* A wall in front of the character */
		FTransform wallTransform(FVector3(area + 3.0f, 1.0f, 0.0f));
		Entities::PhysicalBox wall(wallTransform, FVector3(0.1f, 2.0f, 5.0f));
		wall.SetMass(0.0f);

		for (int i = 0; i < 120; ++i)
		{
			controller.Move({ settings.speed * kStep, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		const float blockedX = controller.GetPosition().x;
		std::cout << "  blocked character x=" << blockedX << "\n";
		Check(blockedX > area + 1.5f && blockedX < area + 2.5f, "the character is stopped by the wall");

		/* The character respects the collision layers */
		engine.SetLayerCollision(1, 2, false);
		controller.SetLayer(2);
		controller.SetPosition({ area, 3.0f, 0.0f });

		for (int i = 0; i < 120; ++i)
		{
			controller.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(controller.GetPosition().y < 0.0f, "the character ignores the layers it does not collide with");

		engine.SetLayerCollision(1, 2, true);
		controller.SetLayer(0);

		/* A disabled controller is released */
		const FVector3 frozenPosition = controller.GetPosition();
		controller.SetEnabled(false);

		Check(!controller.IsEnabled(), "the character controller can be disabled");
		Check(!controller.Move({ 10.0f, 0.0f, 0.0f }, kStep), "a disabled character does not move");
		Check(NearlyEqual(controller.GetPosition().x, frozenPosition.x), "a disabled character keeps its position");

		controller.SetEnabled(true);
		Check(controller.IsEnabled(), "the character controller can be enabled back");

		/* A character only moves through the scene queries: the simulation never simulates its
		 * pairs, so the dynamic bodies pass through it (Its triggers are covered by section 17) */
		FTransform ghostFloorTransform(FVector3(area + 30.0f, 0.0f, 0.0f));
		Entities::PhysicalBox ghostFloor(ghostFloorTransform, FVector3(5.0f, 0.1f, 5.0f));
		ghostFloor.SetMass(0.0f);

		Entities::CharacterController ghostController(settings);
		ghostController.SetPosition({ area + 30.0f, 3.0f, 0.0f });

		for (int i = 0; i < 240; ++i)
		{
			ghostController.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(ghostController.IsGrounded(), "a character standing still is grounded");

		/* A body dropped on the character passes through it and reaches the floor */
		FTransform droppedTransform(FVector3(area + 30.0f, 8.0f, 0.0f));
		Entities::PhysicalBox dropped(droppedTransform, FVector3(0.2f, 0.2f, 0.2f));

		for (int i = 0; i < 240; ++i)
		{
			ghostController.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		const float droppedY = dropped.GetTransform().GetWorldPosition().y;
		std::cout << "  dynamic body dropped on a character y=" << droppedY << "\n";

		Check(droppedY > 0.2f && droppedY < 0.5f, "dynamic bodies fall through the character controller and reach the floor");
	}

	/* ---------------------------------------------------------------- 10. joints */
	std::cout << "\njoints\n";
	{
		Settings::JointSettings settings;
		settings.type = Settings::EJointType::DISTANCE;
		settings.limitEnabled = true;
		settings.minLimit = 0.0f;
		settings.maxLimit = 2.0f;

		FTransform anchorTransform(FVector3(1200.0f, 10.0f, 0.0f));
		Entities::PhysicalBox anchor(anchorTransform, FVector3(0.2f, 0.2f, 0.2f));
		anchor.SetMass(0.0f);

		FTransform hangingTransform(FVector3(1200.0f, 8.0f, 0.0f));
		Entities::PhysicalBox hanging(hangingTransform, FVector3(0.2f, 0.2f, 0.2f));
		hanging.SetMass(1.0f);

		Entities::Joint distanceJoint(anchor, hanging, settings);

		Check(distanceJoint.IsValid(), "a distance joint is created between two bodies");

		for (int i = 0; i < 180; ++i)
			engine.Update(kStep);

		auto distance = [] (Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second)
		{
			return FVector3::Distance(p_first.GetTransform().GetWorldPosition(), p_second.GetTransform().GetWorldPosition());
		};

		float currentDistance = distance(anchor, hanging);
		std::cout << "  hanging distance=" << currentDistance << "\n";
		Check(NearlyEqual(currentDistance, 2.0f, 0.1f), "the distance joint keeps the bodies at its maximum distance");

		distanceJoint.SetLimits(0.0f, 0.5f);

		for (int i = 0; i < 180; ++i)
			engine.Update(kStep);

		currentDistance = distance(anchor, hanging);
		std::cout << "  distance after limit change=" << currentDistance << "\n";
		Check(currentDistance < 1.0f, "the limits of a joint can be changed at runtime");

		/* A fixed joint keeps the relative pose of the two bodies */
		Settings::JointSettings fixedSettings;
		fixedSettings.type = Settings::EJointType::FIXED;

		/* The frames of the joint have to match in world space: the anchor is placed on the
		 * second body, so that the joint keeps the initial relative pose of the two bodies */
		fixedSettings.localAnchor = { 1.0f, -2.0f, 0.0f };
		fixedSettings.connectedLocalAnchor = { 0.0f, 0.0f, 0.0f };

		FTransform fixedAnchorTransform(FVector3(1300.0f, 10.0f, 0.0f));
		Entities::PhysicalBox fixedAnchor(fixedAnchorTransform, FVector3(0.2f, 0.2f, 0.2f));
		fixedAnchor.SetMass(0.0f);

		FTransform fixedBodyTransform(FVector3(1301.0f, 8.0f, 0.0f));
		Entities::PhysicalBox fixedBody(fixedBodyTransform, FVector3(0.2f, 0.2f, 0.2f));
		fixedBody.SetMass(1.0f);

		const float initialFixedDistance = distance(fixedAnchor, fixedBody);

		Entities::Joint fixedJoint(fixedAnchor, fixedBody, fixedSettings);
		Check(fixedJoint.IsValid(), "a fixed joint is created between two bodies");

		for (int i = 0; i < 180; ++i)
			engine.Update(kStep);

		Check(NearlyEqual(distance(fixedAnchor, fixedBody), initialFixedDistance, 0.1f), "the fixed joint keeps the bodies together");

		/* A revolute joint does not let the bodies separate, even under gravity */
		Settings::JointSettings revoluteSettings;
		revoluteSettings.type = Settings::EJointType::REVOLUTE;
		revoluteSettings.axis = { 1.0f, 0.0f, 0.0f };
		revoluteSettings.limitEnabled = true;
		revoluteSettings.minLimit = -45.0f;
		revoluteSettings.maxLimit = 45.0f;

		FTransform revoluteAnchorTransform(FVector3(1400.0f, 10.0f, 0.0f));
		Entities::PhysicalBox revoluteAnchor(revoluteAnchorTransform, FVector3(0.2f, 0.2f, 0.2f));
		revoluteAnchor.SetMass(0.0f);

		FTransform armTransform(FVector3(1401.0f, 10.0f, 0.0f));
		Entities::PhysicalBox arm(armTransform, FVector3(1.0f, 0.1f, 0.1f));
		arm.SetMass(1.0f);

		Entities::Joint revoluteJoint(revoluteAnchor, arm, revoluteSettings);
		Check(revoluteJoint.IsValid(), "a revolute joint is created between two bodies");

		for (int i = 0; i < 180; ++i)
			engine.Update(kStep);

		Check(distance(revoluteAnchor, arm) < 1.5f, "the revolute joint keeps the arm attached");

		/* Recreating a body (Kinematic change) invalidates the joint, which is recreated on demand */
		fixedBody.SetKinematic(true);
		Check(!fixedJoint.IsValid(), "recreating a body invalidates its joints");
		Check(fixedJoint.Update(), "an invalidated joint can be recreated");

		/* A joint cannot outlive the objects it links */
		auto* temporaryAnchorTransform = new FTransform(FVector3(1500.0f, 10.0f, 0.0f));
		auto* temporaryBodyTransform = new FTransform(FVector3(1500.0f, 8.0f, 0.0f));

		auto* temporaryAnchor = new Entities::PhysicalBox(*temporaryAnchorTransform, FVector3(0.2f, 0.2f, 0.2f));
		auto* temporaryBody = new Entities::PhysicalBox(*temporaryBodyTransform, FVector3(0.2f, 0.2f, 0.2f));
		auto* temporaryJoint = new Entities::Joint(*temporaryAnchor, *temporaryBody, settings);

		Check(temporaryJoint->IsValid(), "a temporary joint is created");

		delete temporaryAnchor;
		Check(!temporaryJoint->IsValid(), "destroying a linked body invalidates the joint");

		delete temporaryBody;
		delete temporaryJoint;
		delete temporaryAnchorTransform;
		delete temporaryBodyTransform;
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

	/* ---------------------------------------------------------------- 11. compound shapes */
	std::cout << "\ncompound shapes\n";
	{
		FTransform groundTransform(FVector3(1600.0f, 0.0f, 0.0f));
		Entities::PhysicalBox ground(groundTransform, FVector3(10.0f, 0.5f, 10.0f));
		ground.SetMass(0.0f);

		FTransform bodyTransform(FVector3(1600.0f, 4.0f, 0.0f));
		Entities::PhysicalBox body(bodyTransform, FVector3(0.5f, 0.5f, 0.5f));
		body.SetMass(1.0f);

		Check(body.GetShapeCount() == 1, "a physical object starts with a single shape");

		/* A second box hanging 1 unit below the main one */
		Settings::ShapeSettings legShape;
		legShape.type = Settings::EShapeType::BOX;
		legShape.size = FVector3(0.5f, 0.5f, 0.5f);
		legShape.position = FVector3(0.0f, -1.0f, 0.0f);

		const std::uint32_t legShapeId = body.AddShape(legShape);

		Check(legShapeId != 0, "an additional shape can be added to a physical object");
		Check(body.GetShapeCount() == 2 && body.HasShape(legShapeId), "the compound collider reports both of its shapes");

		const Settings::ShapeSettings* storedLeg = body.GetShape(legShapeId);
		Check(storedLeg != nullptr && NearlyEqual(storedLeg->position.y, -1.0f), "the settings of an additional shape are stored");

		for (int i = 0; i < 240; ++i)
			engine.Update(kStep);

		float restingY = body.GetTransform().GetWorldPosition().y;
		std::cout << "  resting y with an additional shape=" << restingY << "\n";
		Check(NearlyEqual(restingY, 2.0f, 0.1f), "the additional shape collides with the ground (the body rests 1 unit higher)");

		/* Editing a shape has to move its collision geometry (The leg is brought closer to the
		 * body, so the compound collider is only 1 unit tall below its center) */
		Settings::ShapeSettings movedLeg = legShape;
		movedLeg.position = FVector3(0.0f, -0.5f, 0.0f);
		body.SetShape(legShapeId, movedLeg);

		for (int i = 0; i < 240; ++i)
			engine.Update(kStep);

		restingY = body.GetTransform().GetWorldPosition().y;
		std::cout << "  resting y after moving the shape=" << restingY << "\n";
		Check(NearlyEqual(restingY, 1.5f, 0.1f), "editing an additional shape updates the collision geometry");

		/* A sphere shape inside the main box does not change the resting height */
		Settings::ShapeSettings sphereShape;
		sphereShape.type = Settings::EShapeType::SPHERE;
		sphereShape.radius = 0.5f;
		const std::uint32_t sphereShapeId = body.AddShape(sphereShape);

		Check(body.GetShapeCount() == 3, "sphere shapes can be added");
		Check(body.GetShape(sphereShapeId) != nullptr && body.GetShape(sphereShapeId)->type == Settings::EShapeType::SPHERE, "the type of an additional shape is kept");

		/* Sphere and capsule shapes are created from their radius and height */
		FTransform offsetTransform(FVector3(1650.0f, 10.0f, 0.0f));
		Entities::PhysicalBox offsetBody(offsetTransform, FVector3(0.2f, 0.2f, 0.2f));
		offsetBody.SetMass(0.0f);

		Settings::ShapeSettings sideSphere;
		sideSphere.type = Settings::EShapeType::SPHERE;
		sideSphere.radius = 1.0f;
		sideSphere.position = FVector3(3.0f, 0.0f, 0.0f);
		offsetBody.AddShape(sideSphere);

		Settings::ShapeSettings sideCapsule;
		sideCapsule.type = Settings::EShapeType::CAPSULE;
		sideCapsule.radius = 0.5f;
		sideCapsule.height = 2.0f;
		sideCapsule.position = FVector3(6.0f, 0.0f, 0.0f);
		offsetBody.AddShape(sideCapsule);

		engine.Update(kStep);

		auto sphereHit = engine.Raycast({ 1653.0f, 10.0f, 5.0f }, { 0.0f, 0.0f, -1.0f }, 20.0f);
		Check(sphereHit.has_value() && sphereHit->FirstResultObject == &offsetBody, "a sphere shape added at a local offset is simulated");

		/* The capsule is 3 units tall along Y (radius 0.5, cylinder height 2) */
		auto capsuleHit = engine.Raycast({ 1656.0f, 20.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 15.0f);
		Check(capsuleHit.has_value(), "a capsule shape added at a local offset is simulated");

		auto missedCapsule = engine.Raycast({ 1656.0f, 20.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, 5.0f);
		Check(!missedCapsule.has_value(), "a capsule shape added at a local offset is Y aligned");

		/* Additional shapes follow the scale of their owner */
		FTransform scaledTransform(FVector3(1700.0f, 10.0f, 0.0f));
		scaledTransform.SetLocalScale(FVector3(2.0f, 2.0f, 2.0f));
		Entities::PhysicalBox scaledBody(scaledTransform, FVector3(0.1f, 0.1f, 0.1f));
		scaledBody.SetMass(0.0f);
		scaledBody.AddShape(legShape);

		engine.Update(kStep);

		auto scaledWidthHit = engine.Raycast({ 1700.9f, 8.0f, 5.0f }, { 0.0f, 0.0f, -1.0f }, 20.0f);
		Check(scaledWidthHit.has_value(), "the additional shapes are scaled with their owner");

		auto scaledOffsetHit = engine.Raycast({ 1700.0f, 7.2f, 5.0f }, { 0.0f, 0.0f, -1.0f }, 20.0f);
		Check(scaledOffsetHit.has_value(), "the local offset of an additional shape is scaled with its owner");

		/* Removing the shape has to remove its collision geometry */
		body.RemoveShape(legShapeId);

		Check(body.GetShapeCount() == 2 && !body.HasShape(legShapeId), "an additional shape can be removed");

		for (int i = 0; i < 240; ++i)
			engine.Update(kStep);

		restingY = body.GetTransform().GetWorldPosition().y;
		std::cout << "  resting y after removing the shape=" << restingY << "\n";
		Check(NearlyEqual(restingY, 1.0f, 0.1f), "removing an additional shape updates the collisions");

		/* The additional shapes are attached again when the body is recreated */
		body.SetKinematic(true);
		Check(body.GetShapeCount() == 2 && body.HasShape(sphereShapeId), "the additional shapes survive a body recreation");

		body.SetKinematic(false);

		for (int i = 0; i < 120; ++i)
			engine.Update(kStep);

		restingY = body.GetTransform().GetWorldPosition().y;
		Check(NearlyEqual(restingY, 1.0f, 0.1f), "the additional shapes are recreated along with their body");

		/* Every shape of a trigger is a trigger shape */
		FTransform compoundTriggerTransform(FVector3(1800.0f, 10.0f, 0.0f));
		Entities::PhysicalBox compoundTrigger(compoundTriggerTransform, FVector3(0.5f, 0.5f, 0.5f));
		compoundTrigger.SetMass(0.0f);
		compoundTrigger.SetTrigger(true);

		Settings::ShapeSettings lowerVolume;
		lowerVolume.size = FVector3(1.0f, 1.0f, 1.0f);
		lowerVolume.position = FVector3(0.0f, -5.0f, 0.0f);
		compoundTrigger.AddShape(lowerVolume);

		int compoundTriggerStarts = 0;
		compoundTrigger.TriggerStartEvent += [&compoundTriggerStarts](Entities::PhysicalObject&) { ++compoundTriggerStarts; };

		/* The probe is inside the additional shape only */
		FTransform probeTransform(FVector3(1800.0f, 5.0f, 0.0f));
		Entities::PhysicalBox probe(probeTransform, FVector3(0.2f, 0.2f, 0.2f));

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(compoundTriggerStarts == 1, "every shape of a compound trigger is a trigger shape");
	}

	/* ---------------------------------------------------------------- 12. contact details */
	std::cout << "\ncontact details\n";
	{
		FTransform groundTransform(FVector3(1900.0f, 0.0f, 0.0f));
		Entities::PhysicalBox ground(groundTransform, FVector3(10.0f, 0.5f, 10.0f));
		ground.SetMass(0.0f);

		FTransform boxTransform(FVector3(1900.0f, 4.0f, 0.0f));
		Entities::PhysicalBox box(boxTransform, FVector3(0.5f, 0.5f, 0.5f));
		box.SetMass(1.0f);

		int startCount = 0, stayCount = 0, stopCount = 0;
		Entities::ContactInfo boxContact;
		Entities::ContactInfo groundContact;
		float impactImpulse = 0.0f;

		box.ContactStartEvent += [&](Entities::PhysicalObject&, const Entities::ContactInfo& p_contact)
		{
			++startCount;
			boxContact = p_contact;
			impactImpulse = p_contact.impulse.y;
		};
		box.ContactStayEvent += [&](Entities::PhysicalObject&, const Entities::ContactInfo& p_contact)
		{
			++stayCount;
			boxContact = p_contact;
		};
		box.ContactStopEvent += [&](Entities::PhysicalObject&, const Entities::ContactInfo&) { ++stopCount; };
		ground.ContactStartEvent += [&](Entities::PhysicalObject&, const Entities::ContactInfo& p_contact) { groundContact = p_contact; };

		for (int i = 0; i < 240; ++i)
			engine.Update(kStep);

		std::cout << "  contact y=" << boxContact.position.y << " normal y=" << boxContact.normal.y << " impact impulse y=" << impactImpulse << "\n";

		Check(startCount == 1, "a single contact start is reported when the body lands");
		Check(stayCount > 10, "contact stay events are reported while the body is resting");
		Check(NearlyEqual(boxContact.position.y, 0.5f, 0.1f), "the contact point is on the surface of the ground");
		Check(boxContact.normal.y > 0.9f, "the contact normal points from the other object toward this one");
		Check(groundContact.normal.y < -0.9f, "the contact normal is relative to the object receiving the event");
		Check(std::abs(impactImpulse) > 0.5f, "the contact impulse is reported");
		Check(FVector3::Dot(boxContact.normal, boxContact.impulse) > 0.0f, "the contact impulse pushes the body along its normal");

		/* Throwing the body away ends the contact */
		box.AddImpulse(FVector3(0.0f, 40.0f, 0.0f));

		for (int i = 0; i < 30; ++i)
			engine.Update(kStep);

		Check(stopCount >= 1, "a contact stop is reported when the contact ends");
	}

	/* ---------------------------------------------------------------- 13. trigger/trigger */
	std::cout << "\ntrigger/trigger overlaps\n";
	{
		FTransform firstTransform(FVector3(2000.0f, 10.0f, 0.0f));
		Entities::PhysicalBox firstTrigger(firstTransform, FVector3(1.0f, 1.0f, 1.0f));
		firstTrigger.SetMass(0.0f);
		firstTrigger.SetTrigger(true);

		/* Overlapping the first trigger, PhysX would never report such a pair */
		FTransform secondTransform(FVector3(2001.5f, 10.0f, 0.0f));
		Entities::PhysicalBox secondTrigger(secondTransform, FVector3(1.0f, 1.0f, 1.0f));
		secondTrigger.SetMass(0.0f);
		secondTrigger.SetTrigger(true);

		int firstStarts = 0, firstStays = 0, firstStops = 0;
		int secondStarts = 0, secondStays = 0, secondStops = 0;

		firstTrigger.TriggerStartEvent += [&firstStarts](Entities::PhysicalObject&) { ++firstStarts; };
		firstTrigger.TriggerStayEvent += [&firstStays](Entities::PhysicalObject&) { ++firstStays; };
		firstTrigger.TriggerStopEvent += [&firstStops](Entities::PhysicalObject&) { ++firstStops; };

		secondTrigger.TriggerStartEvent += [&secondStarts](Entities::PhysicalObject&) { ++secondStarts; };
		secondTrigger.TriggerStayEvent += [&secondStays](Entities::PhysicalObject&) { ++secondStays; };
		secondTrigger.TriggerStopEvent += [&secondStops](Entities::PhysicalObject&) { ++secondStops; };

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(firstStarts == 1 && secondStarts == 1, "two overlapping triggers get a single TriggerStart each");
		Check(firstStays > 1 && secondStays > 1, "two overlapping triggers get TriggerStay every step");

		/* Moving a trigger away ends the overlap */
		secondTransform.SetLocalPosition(FVector3(2100.0f, 10.0f, 0.0f));

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(firstStops == 1 && secondStops == 1, "moving a trigger away sends TriggerStop to both triggers");

		const int staysAfterStop = firstStays;

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(firstStays == staysAfterStop, "no ghost TriggerStay is sent once a trigger overlap is over");

		/* Two triggers respect the collision layers */
		FTransform thirdTransform(FVector3(2000.0f, 20.0f, 0.0f));
		Entities::PhysicalBox thirdTrigger(thirdTransform, FVector3(1.0f, 1.0f, 1.0f));
		thirdTrigger.SetMass(0.0f);
		thirdTrigger.SetTrigger(true);
		thirdTrigger.SetLayer(7);

		FTransform fourthTransform(FVector3(2000.0f, 20.0f, 0.0f));
		Entities::PhysicalBox fourthTrigger(fourthTransform, FVector3(1.0f, 1.0f, 1.0f));
		fourthTrigger.SetMass(0.0f);
		fourthTrigger.SetTrigger(true);
		fourthTrigger.SetLayer(8);

		int fourthStarts = 0;
		fourthTrigger.TriggerStartEvent += [&fourthStarts](Entities::PhysicalObject&) { ++fourthStarts; };

		engine.SetLayerCollision(7, 8, false);

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(fourthStarts == 0, "two triggers on layers that do not collide are ignored");

		engine.SetLayerCollision(7, 8, true);

		for (int i = 0; i < 5; ++i)
			engine.Update(kStep);

		Check(fourthStarts == 1, "two triggers on layers that collide are detected");
	}

	/* ---------------------------------------------------------------- 16. mesh trigger */
	std::cout << "\nmesh triggers\n";
	{
		const std::vector<FVector3> vertices{
			{ -2.0f, 0.0f, -2.0f },
			{  2.0f, 0.0f, -2.0f },
			{  2.0f, 0.0f,  2.0f },
			{ -2.0f, 0.0f,  2.0f }
		};

		const std::vector<std::uint32_t> indices{ 0, 2, 1, 0, 3, 2 };

		FTransform meshTransform(FVector3(2200.0f, 0.0f, 0.0f));
		Entities::PhysicalMesh mesh(meshTransform, vertices, indices);

		/* PhysX does not support triangle meshes as trigger shapes: the request is ignored
		 * instead of leaving the shape with neither the trigger nor the simulation flag */
		Check(mesh.SupportsTrigger() == false, "a triangle mesh does not support the trigger flag");

		mesh.SetTrigger(true);
		Check(!mesh.IsTrigger(), "asking a triangle mesh to become a trigger is ignored");

		FTransform boxTransform(FVector3(2200.0f, 3.0f, 0.0f));
		Entities::PhysicalBox box(boxTransform, FVector3(0.2f, 0.2f, 0.2f));

		for (int i = 0; i < 240; ++i)
			engine.Update(kStep);

		const float restingY = box.GetTransform().GetWorldPosition().y;
		std::cout << "  resting y on the rejected trigger mesh=" << restingY << "\n";
		Check(restingY > 0.15f && restingY < 0.3f, "a triangle mesh keeps colliding after a trigger request");

		/* Convex hulls, on the other hand, are supported */
		const std::vector<FVector3> hullVertices{
			{ -0.5f, -0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f },
			{ 0.5f,  0.5f, -0.5f }, { -0.5f,  0.5f, -0.5f },
			{ -0.5f, -0.5f,  0.5f }, { 0.5f, -0.5f,  0.5f },
			{ 0.5f,  0.5f,  0.5f }, { -0.5f,  0.5f,  0.5f }
		};

		FTransform convexTransform(FVector3(2300.0f, 0.0f, 0.0f));
		Entities::PhysicalConvex convex(convexTransform, hullVertices);

		convex.SetTrigger(true);
		Check(convex.IsTrigger(), "a convex hull can be a trigger");
	}

	/* ---------------------------------------------------------------- 17. character triggers */
	std::cout << "\ncharacter controller triggers\n";
	{
		Settings::CharacterControllerSettings settings;
		settings.layer = 0;

		FTransform walkFloorTransform(FVector3(2400.0f, 0.0f, 0.0f));
		Entities::PhysicalBox walkFloor(walkFloorTransform, FVector3(5.0f, 0.1f, 5.0f));
		walkFloor.SetMass(0.0f);

		Entities::CharacterController walker(settings);
		walker.SetPosition({ 2400.0f, 3.0f, 0.0f });

		/* A coin (A static trigger on the layer of the character) at the feet of the character */
		FTransform coinTransform(FVector3(2400.0f, 0.6f, 0.0f));
		Entities::PhysicalBox coin(coinTransform, FVector3(0.6f, 0.6f, 0.6f));
		coin.SetMass(0.0f);
		coin.SetTrigger(true);

		int coinStarts = 0, coinStays = 0, coinStops = 0;
		int physicalStarts = 0;

		coin.CharacterTriggerStartEvent += [&coinStarts](Entities::CharacterController&) { ++coinStarts; };
		coin.CharacterTriggerStayEvent += [&coinStays](Entities::CharacterController&) { ++coinStays; };
		coin.CharacterTriggerStopEvent += [&coinStops](Entities::CharacterController&) { ++coinStops; };
		coin.TriggerStartEvent += [&physicalStarts](Entities::PhysicalObject&) { ++physicalStarts; };

		for (int i = 0; i < 60; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		std::cout << "  character starts=" << coinStarts << " stays=" << coinStays << " stops=" << coinStops << "\n";

		Check(walker.IsGrounded(), "the character walking on the floor is grounded");
		Check(coinStarts == 1, "a character controller activates the triggers it overlaps");
		Check(coinStays > 0, "a character controller keeps the triggers it overlaps alive");
		Check(coinStops == 0, "a character standing in a trigger does not end the overlap");
		Check(physicalStarts == 0, "a character is never reported as a physical trigger pair");

		/* The character walks out of the trigger */
		walker.SetPosition({ 2410.0f, 1.2f, 0.0f });

		for (int i = 0; i < 5; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(coinStops == 1, "leaving a trigger reports the stop of the character overlap");

		const int staysAfterLeaving = coinStays;

		for (int i = 0; i < 10; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(coinStays == staysAfterLeaving, "no ghost character TriggerStay once the overlap is over");

		coin.SetEnabled(false);

		/* A door (A trigger on another layer) only reacts when the layers collide */
		engine.SetLayerCollision(0, 1, false);

		FTransform doorTransform(FVector3(2400.0f, 0.6f, 0.0f));
		Entities::PhysicalBox door(doorTransform, FVector3(0.6f, 0.6f, 0.6f));
		door.SetMass(0.0f);
		door.SetLayer(1);
		door.SetTrigger(true);

		int doorStarts = 0, doorStops = 0;
		door.CharacterTriggerStartEvent += [&doorStarts](Entities::CharacterController&) { ++doorStarts; };
		door.CharacterTriggerStopEvent += [&doorStops](Entities::CharacterController&) { ++doorStops; };

		walker.SetPosition({ 2400.0f, 1.2f, 0.0f });

		for (int i = 0; i < 10; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(doorStarts == 0, "a character ignores the triggers of the layers it does not collide with");

		engine.SetLayerCollision(0, 1, true);

		for (int i = 0; i < 10; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(doorStarts == 1, "a character activates the triggers of the layers it collides with");

		/* Disabling the trigger while the character is inside reports a stop */
		door.SetEnabled(false);

		for (int i = 0; i < 5; ++i)
		{
			walker.Move({ 0.0f, 0.0f, 0.0f }, kStep);
			engine.Update(kStep);
		}

		Check(doorStops == 1, "disabling a trigger reports the stop of the character overlap");
	}

	std::cout << "\n" << (g_failures == 0 ? "all checks passed" : std::to_string(g_failures) + " check(s) failed") << "\n";

	return g_failures == 0 ? 0 : 1;
}
