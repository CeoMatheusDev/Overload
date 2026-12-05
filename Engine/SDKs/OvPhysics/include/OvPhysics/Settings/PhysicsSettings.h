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
	* Physics backend selection. AUTO picks PhysX when it has been compiled in,
	* and falls back to Bullet otherwise.
	*/
	enum class EPhysicsBackend
	{
		AUTO,
		BULLET,
		PHYSX
	};

	/**
	* Data structure to give to the PhysicsEngine constructor to setup its settings
	*/
	struct PhysicsSettings
	{
		OvMaths::FVector3 gravity = { 0.0f, -9.81f, 0.f };
		EPhysicsBackend backend = EPhysicsBackend::AUTO;
	};
}
