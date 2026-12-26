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
		* Simulate the physics. This method call is decomposed in 3 things:
		* - Pre-Update (Apply FTransforms to PhysX transforms, called every Update call)
		* - Simulation (Simulate the physics, called 60 times per seconds)
		* - Post-Update (Apply the simulation results, PhysX transforms, to FTransforms)
		* This methods returns true if the call invoked a physics simulation
		*/
		bool Update(float p_deltaTime);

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

		static physx::PxFilterFlags SimulationFilterShader(
			physx::PxFilterObjectAttributes p_attributes0, physx::PxFilterData p_filterData0,
			physx::PxFilterObjectAttributes p_attributes1, physx::PxFilterData p_filterData1,
			physx::PxPairFlags& p_pairFlags, const void* p_constantBlock, physx::PxU32 p_constantBlockSize);

	private:
		physx::PxFoundation*		m_foundation = nullptr;
		physx::PxPhysics*			m_physics = nullptr;
		physx::PxScene*				m_scene = nullptr;
		physx::PxDefaultCpuDispatcher*	m_dispatcher = nullptr;
		physx::PxDefaultAllocator*	m_allocator = nullptr;
		physx::PxDefaultErrorCallback* m_errorCallback = nullptr;

		struct TriggerContact
		{
			Entities::PhysicalObject* first = nullptr;
			Entities::PhysicalObject* second = nullptr;
			std::uint32_t lastFrame = 0;
		};

		std::unordered_map<physx::PxActor*, Entities::PhysicalObject*> m_actorToPhysicalObject;
		std::map<std::pair<std::uintptr_t, std::uintptr_t>, TriggerContact> m_triggerEvents;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>> m_physicalObjects;
		std::uint32_t m_currentFrame = 0;
	};
}
