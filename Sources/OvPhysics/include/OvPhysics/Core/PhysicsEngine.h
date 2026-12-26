/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include <PxFiltering.h>
#include <PxSimulationEventCallback.h>

#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Entities/RaycastHit.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

namespace physx
{
	class PxFoundation;
	class PxPhysics;
	class PxScene;
	class PxControllerManager;
	class PxDefaultCpuDispatcher;
	class PxRigidActor;
	class PxDefaultAllocator;
	class PxDefaultErrorCallback;
}

namespace OvPhysics::Core
{
	/**
	* Main class of OvPhysics, it handles the creation of the physical world. It must be created
	* before any PhysicalObject to ensure PhysicalObject consideration
	*/
	class PhysicsEngine : public physx::PxSimulationEventCallback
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
		* Simulate the physics. The given time is accumulated and consumed using fixed steps
		* (see Settings::PhysicsSettings::fixedTimeStep), which means that a single call can
		* simulate the physics 0, 1 or multiple times. Each simulation step is decomposed in 3 things:
		* - Pre-Update (Apply FTransforms to PhysX transforms)
		* - Simulation (Simulate the physics using the fixed time step)
		* - Post-Update (Apply the simulation results, PhysX transforms, to FTransforms)
		* Returns the amount of fixed steps that have been simulated (0 if the physics did not run)
		*/
		std::uint32_t Update(float p_deltaTime);

		/**
		* Returns the fixed duration (in seconds) of a single simulation step
		*/
		float GetFixedTimeStep() const;

		/**
		* Defines the fixed duration (in seconds) of a single simulation step
		* @param p_fixedTimeStep
		*/
		void SetFixedTimeStep(float p_fixedTimeStep);

		/* Casts a ray against all Physical Object in the Scene and returns information on what was hit
		 * @param p_origin
		 * @param p_end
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

		/**
		* Defines which collision layers interact with each other and refilters the objects
		* already in the scene
		* @param p_collisionMatrix
		*/
		void SetCollisionMatrix(const Settings::CollisionMatrix& p_collisionMatrix);

		/**
		* Returns the current collision matrix
		*/
		const Settings::CollisionMatrix& GetCollisionMatrix() const;

		/**
		* Defines if two collision layers should interact and refilters the objects already in
		* the scene
		* @param p_layerA
		* @param p_layerB
		* @param p_enabled
		*/
		void SetLayerCollision(std::uint32_t p_layerA, std::uint32_t p_layerB, bool p_enabled);

		/**
		* Returns true if two collision layers interact
		* @param p_layerA
		* @param p_layerB
		*/
		bool IsLayerCollisionEnabled(std::uint32_t p_layerA, std::uint32_t p_layerB) const;

		/* PxSimulationEventCallback */
		void onConstraintBreak(physx::PxConstraintInfo* p_constraints, physx::PxU32 p_count) override;
		void onWake(physx::PxActor** p_actors, physx::PxU32 p_count) override;
		void onSleep(physx::PxActor** p_actors, physx::PxU32 p_count) override;
		void onContact(const physx::PxContactPairHeader& p_pairHeader, const physx::PxContactPair* p_pairs, physx::PxU32 p_nbPairs) override;
		void onTrigger(physx::PxTriggerPair* p_pairs, physx::PxU32 p_count) override;
		void onAdvance(const physx::PxRigidBody* const* p_bodyBuffer, const physx::PxTransform* p_poseBuffer, physx::PxU32 p_count) override;

	private:
		void PreUpdate();
		void PostUpdate();

		void ListenToPhysicalObjects();

		void Consider(OvPhysics::Entities::PhysicalObject& p_toConsider);
		void Unconsider(OvPhysics::Entities::PhysicalObject& p_toUnconsider);

		void Consider(physx::PxRigidActor& p_toConsider);
		void Unconsider(physx::PxRigidActor& p_toUnconsider);

		Entities::PhysicalObject* FindPhysicalObject(physx::PxActor* p_actor) const;

		void TriggerStayEvents();

		/**
		* PhysX never reports pairs made of two trigger shapes, so overlapping triggers are
		* detected by the engine itself (One overlap query per trigger shape, per step)
		*/
		void TriggerTriggerEvents();

		/**
		* Registers a trigger contact, invoking the TriggerStart event if the pair is new
		* @param p_first
		* @param p_second
		* @param p_manual Defines if the contact has been detected by the engine instead of PhysX
		*/
		void ReportTriggerContact(Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second, bool p_manual);

		/**
		* Reapplies the collision filters of every physical object and forces PhysX to re-filter
		* the pairs they are part of
		*/
		void RefilterPhysicalObjects();

		/**
		* Removes every pending trigger contact involving the given physical object
		* @param p_object
		* @param p_notify Defines if the TriggerStop events should be invoked (must be false
		* when the object is being destroyed, since it cannot be safely handled by its listeners)
		*/
		void ClearTriggerContacts(Entities::PhysicalObject& p_object, bool p_notify);

		static physx::PxFilterFlags SimulationFilterShader(
			physx::PxFilterObjectAttributes p_attributes0, physx::PxFilterData p_filterData0,
			physx::PxFilterObjectAttributes p_attributes1, physx::PxFilterData p_filterData1,
			physx::PxPairFlags& p_pairFlags, const void* p_constantBlock, physx::PxU32 p_constantBlockSize);

	private:
		physx::PxFoundation*		m_foundation = nullptr;
		physx::PxPhysics*			m_physics = nullptr;
		physx::PxScene*				m_scene = nullptr;
		physx::PxControllerManager*	m_controllerManager = nullptr;
		physx::PxDefaultCpuDispatcher*	m_dispatcher = nullptr;
		physx::PxDefaultAllocator*	m_allocator = nullptr;
		physx::PxDefaultErrorCallback* m_errorCallback = nullptr;

		struct TriggerContact
		{
			Entities::PhysicalObject* first = nullptr;
			Entities::PhysicalObject* second = nullptr;
			std::uint32_t lastFrame = 0;

			/* Manual contacts are refreshed every frame by TriggerTriggerEvents, so the frames
			 * they have been seen during allow to detect the end of the overlap */
			bool manual = false;
			std::uint32_t seenFrame = 0;
		};

		std::unordered_map<physx::PxActor*, Entities::PhysicalObject*> m_actorToPhysicalObject;
		std::map<std::pair<std::uintptr_t, std::uintptr_t>, TriggerContact> m_triggerEvents;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>> m_physicalObjects;
		std::uint32_t m_currentFrame = 0;

		/* Collision layers */
		Settings::CollisionMatrix m_collisionMatrix;

		/* Fixed time step simulation */
		float m_fixedTimeStep = 1.0f / 60.0f;
		std::uint32_t m_maxSubSteps = 8;
		float m_accumulator = 0.0f;
	};
}
