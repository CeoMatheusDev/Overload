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
	* Data structure to give to the PhysicsEngine constructor to setup its settings
	*/
	struct PhysicsSettings
	{
		OvMaths::FVector3 gravity = { 0.0f, -9.81f, 0.f };

		/**
		* Fixed timestep (in seconds) at which the simulation is integrated.
		* PhysicsEngine::Update accumulates the frame delta-time and steps the
		* world by this fixed step, which makes the simulation deterministic
		* and independent of the framerate.
		*/
		float fixedTimeStep = 1.0f / 60.0f;

		/**
		* Maximum number of fixed steps executed per Update call. Excess
		* accumulated time is dropped beyond this cap, which protects against
		* the "spiral of death" after a frame hitch.
		*/
		int maxSubSteps = 10;

		/**
		* Number of iterations of the sequential impulse constraint solver.
		* Higher values make stacks more rigid/stable at a CPU cost.
		*/
		int solverIterations = 10;

		/**
		* When true (default), bodies start ACTIVE and are allowed to sleep
		* when they stop moving. When false, bodies are forced to
		* ALWAYS_ACTIVE (legacy behaviour, useful for bodies that are moved
		* by scripted velocity changes every frame).
		*/
		bool allowSleeping = true;
	};
}
