/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FVector3.h>

namespace OvPhysics::Settings
{
	/**
	* Specifies the settings of a physical body.
	* A BodySettings snapshot is taken before a body is destroyed and restored
	* when it is recreated, so every field below survives body recreation
	* (shape changes, kinematic toggles are not recreated anymore, ...).
	*/
	struct BodySettings
	{
		OvMaths::FVector3 linearVelocity = OvMaths::FVector3::Zero;
		OvMaths::FVector3 angularVelocity = OvMaths::FVector3::Zero;
		OvMaths::FVector3 linearFactor = OvMaths::FVector3::One;
		OvMaths::FVector3 angularFactor = OvMaths::FVector3::One;
		float restitution = 0.f;
		float friction = 0.5f;
		bool isTrigger = false;
		bool isKinematic = false;

		/* Damping defaults match Bullet's btRigidBodyConstructionInfo defaults,
		 * so adding these fields does not change the previous behaviour. */
		float linearDamping = 0.04f;
		float angularDamping = 0.1f;

		/* Multiplier applied to the world gravity for this body (1 = world gravity,
		 * 0 = floating in the air, 0.5 = moon-like gravity, ...). */
		float gravityScale = 1.f;

		/* OvPhysics::Entities::PhysicalObject::EActivationState as int
		 * (kept as int to avoid a circular dependency with PhysicalObject.h). */
		int activationState = 1; // ACTIVE

		/* Broadphase collision filtering (see btBroadphaseProxy filter constants):
		 * group 1 (DefaultFilter) and mask -1 (AllFilter) preserve the previous
		 * "everything collides with everything" behaviour. */
		int collisionGroup = 1;
		int collisionMask = -1;
	};
}
