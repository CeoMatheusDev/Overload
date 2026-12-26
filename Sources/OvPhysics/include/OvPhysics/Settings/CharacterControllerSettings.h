/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

#include <OvMaths/FVector3.h>

#include <OvPhysics/Settings/CollisionMatrix.h>

namespace OvPhysics::Settings
{
	/**
	* Data structure used to create a character controller
	*/
	struct CharacterControllerSettings
	{
		/**
		* Radius of the capsule
		*/
		float radius = 0.5f;

		/**
		* Distance between the two sphere centers of the capsule
		*/
		float height = 1.0f;

		/**
		* Maximum slope (In degrees) the character can climb
		*/
		float slopeLimit = 45.0f;

		/**
		* Maximum height of an obstacle the character can step over
		*/
		float stepOffset = 0.3f;

		/**
		* Offset used by the contact generation
		*/
		float contactOffset = 0.1f;

		/**
		* Density of the kinematic actor created by PhysX for the controller
		*/
		float density = 10.0f;

		/**
		* Gravity applied to the character by OvPhysics (in units per second per second)
		*/
		float gravity = -9.81f;

		/**
		* Height of the jump of the character
		*/
		float jumpHeight = 1.0f;

		/**
		* Maximum horizontal speed of the character (In units per second)
		*/
		float speed = 5.0f;

		/**
		* Collision layer of the character (See Settings::CollisionMatrix)
		*/
		std::uint32_t layer = 0;
	};
}
