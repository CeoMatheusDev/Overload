/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <PxFiltering.h>
#include <PxSimulationEventCallback.h>

#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Entities/RaycastHit.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

namespace OvPhysics::Entities { class CharacterController; }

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

		/**
		* An event waiting to be dispatched (See QueueEvent and DispatchEvents)
		*/
		struct PendingEvent
		{
			enum class EType
			{
				/* Collision events (Without contact details) */
				COLLISION_START,
				COLLISION_STAY,
				COLLISION_STOP,

				/* Contact events (With the contact point, normal and impulse) */
				CONTACT_START,
				CONTACT_STAY,
				CONTACT_STOP,

				/* Trigger events */
				TRIGGER_START,
				TRIGGER_STAY,
				TRIGGER_STOP,

				/* Character controller/trigger events (Reported to the trigger) */
				CHARACTER_TRIGGER_START,
				CHARACTER_TRIGGER_STAY,
				CHARACTER_TRIGGER_STOP
			};

			/**
			* True for the events reporting that something started to overlap, or keeps
			* overlapping (A listener that disables an object must not receive those anymore,
			* only the stop event that closes the pair)
			*/
			bool IsStartOrStay() const;

			EType type = EType::COLLISION_START;
			Entities::PhysicalObject* target = nullptr;
			Entities::PhysicalObject* other = nullptr;
			Entities::CharacterController* character = nullptr;
			Entities::ContactInfo contact;
		};

		/**
		* Queues an event that will be invoked by DispatchEvents, once the engine is done
		* iterating its own containers. Queueing instead of invoking directly allows a listener
		* to create, disable or destroy physical objects safely (Lua callbacks, "collect an
		* item" style of logic, ...), since the state of the engine is never observed halfway
		* through a mutation
		* @param p_type
		* @param p_target The physical object receiving the event
		* @param p_other The other physical object involved
		*/
		void QueueEvent(PendingEvent::EType p_type, Entities::PhysicalObject& p_target, Entities::PhysicalObject& p_other);

		/**
		* Queues a contact event (Same as above, with the contact details)
		* @param p_type
		* @param p_target
		* @param p_other
		* @param p_contact
		*/
		void QueueEvent(PendingEvent::EType p_type, Entities::PhysicalObject& p_target, Entities::PhysicalObject& p_other, const Entities::ContactInfo& p_contact);

		/**
		* Queues the collision events (And their contact flavour) of a pair of physical objects
		* @param p_type
		* @param p_first
		* @param p_second
		* @param p_firstContact
		* @param p_secondContact
		*/
		void QueueCollision(PendingEvent::EType p_type, Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second, const Entities::ContactInfo& p_firstContact, const Entities::ContactInfo& p_secondContact);

		/**
		* Queues a character controller event (Reported to the trigger the character overlaps)
		* @param p_type
		* @param p_character
		* @param p_trigger
		*/
		void QueueCharacterEvent(PendingEvent::EType p_type, Entities::CharacterController& p_character, Entities::PhysicalObject& p_trigger);

		/**
		* Invokes every pending event. The listeners are allowed to queue new events (Disabling
		* or destroying an object reports its TriggerStop), which are handled by the same loop.
		* Events targeting an object that does not exist anymore are discarded.
		*/
		void DispatchEvents();

		/**
		* Returns true if the given physical object is still known by the engine (The listeners
		* are allowed to destroy physical objects, so a queued event may target an object that
		* does not exist anymore when it is dispatched)
		* @param p_object
		*/
		bool IsPhysicalObjectAlive(const Entities::PhysicalObject* p_object) const;

		/**
		* Returns the physical objects that are alive right now (The result is a copy, so that
		* the listeners are free to create or destroy physical objects while it is iterated)
		*/
		std::vector<Entities::PhysicalObject*> GetAlivePhysicalObjects() const;

		/**
		* A character is not simulated: PhysX never reports the triggers it overlaps, so the
		* engine queries the trigger shapes overlapping the capsule of every controller, once
		* per step, and reports the starts, the stays and the stops to the triggers. The
		* collision layers and the collision matrix are respected, so a character only
		* activates the triggers of the layers it collides with.
		*/
		void CharacterTriggerEvents();

		/**
		* Returns true if the given character controller still exists (The queued character
		* events target a pointer that may have been destroyed in the meantime)
		* @param p_character
		*/
		bool IsCharacterAlive(const Entities::CharacterController* p_character) const;

		/**
		* Erases the character controller/trigger pairs involving the given trigger (Used when
		* a trigger is disabled or destroyed). Listeners are only notified when the object
		* survives the removal.
		* @param p_object
		* @param p_notify
		*/
		void ClearCharacterTriggerContacts(Entities::PhysicalObject& p_object, bool p_notify);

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

		/**
		* A character controller overlapping a trigger (The character is not a physical object,
		* so the pair is keyed by the addresses of both sides)
		*/
		struct CharacterTriggerContact
		{
			Entities::CharacterController* character = nullptr;
			Entities::PhysicalObject* trigger = nullptr;
			std::uint32_t lastFrame = 0;
		};

		std::map<std::pair<std::uintptr_t, std::uintptr_t>, CharacterTriggerContact> m_characterTriggerEvents;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>> m_physicalObjects;
		std::unordered_set<const Entities::PhysicalObject*> m_alivePhysicalObjects;
		std::uint32_t m_currentFrame = 0;

		/* Events are dispatched out of the iterations of the engine, so that a listener can
		 * safely mutate the physical world (See QueueEvent) */
		std::deque<PendingEvent> m_pendingEvents;
		bool m_dispatchingEvents = false;

		/* Collision layers */
		Settings::CollisionMatrix m_collisionMatrix;

		/* Fixed time step simulation */
		float m_fixedTimeStep = 1.0f / 60.0f;
		std::uint32_t m_maxSubSteps = 8;
		float m_accumulator = 0.0f;
	};
}
