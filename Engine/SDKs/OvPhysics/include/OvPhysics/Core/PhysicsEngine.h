/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Entities/RaycastHit.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

namespace OvPhysics::Core
{
	/**
	* Main class of OvPhysics, it handles the creation of the physical world. It must be created
	* before any PhysicalObject to ensure PhysicalObject consideration
	*/
	class PhysicsEngine
	{
	public:
		/**
		* Creates the PhysicsEngine
		* @param p_settings
		*/
		PhysicsEngine(const Settings::PhysicsSettings& p_settings);

		/**
		* Destructor
		*/
		virtual ~PhysicsEngine();

		/**
		* Simulate the physics. This method call is decomposed in 3 things:
		* - For each fixed step, call p_fixedUpdate before advancing the simulation.
		* - Synchronize FTransforms to Bullet, simulate at 60 Hz, then synchronize back.
		* - Perform at most 10 catch-up steps per call.
		* Returns true if at least one physics step was simulated.
		*/
		static constexpr float FixedTimeStep = 1.0f / 60.0f;
		bool Update(float p_deltaTime, const std::function<void(float)>& p_fixedUpdate = {});

		/* Casts a ray against all Physical Object in the Scene and returns information on what was hit
		 * @param p_origin
		 * @param p_direction
		 * @param p_distance
		 */
		std::optional<Entities::RaycastHit> Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance);

		/**
		* Defines the world gravity to apply
		* @param p_gravity
		*/
		void SetGravity(const OvMaths::FVector3& p_gravity);

		/**
		* Returns the current world gravity
		*/
		OvMaths::FVector3 GetGravity() const;

	private:
		void PreUpdate();
		void PostUpdate();

		void HandleContactStart(Entities::PhysicalObject& a, Entities::PhysicalObject& b);
		void HandleContactStop(Entities::PhysicalObject& a, Entities::PhysicalObject& b);

		void ListenToPhysicalObjects();
		void SetCollisionCallback();
		void CheckCollisionStopEvents();
		void Consider(Entities::PhysicalObject& p_obj);
		void Unconsider(Entities::PhysicalObject& p_obj);

	private:
		/* Backend world abstraction */
		std::unique_ptr<Backend::IPhysicsWorld> m_world;
		float m_accumulatedTime = 0.0f;

		static std::map<std::pair<Entities::PhysicalObject*, Entities::PhysicalObject*>, bool> m_collisionEvents;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>> m_physicalObjects;

		/* Event listeners */
		OvTools::Eventing::ListenerID m_createdListener;
		OvTools::Eventing::ListenerID m_destroyedListener;
		OvTools::Eventing::ListenerID m_considerListener;
		OvTools::Eventing::ListenerID m_unconsiderListener;
	};
}