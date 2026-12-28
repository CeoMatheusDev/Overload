/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <map>
#include <optional>
#include <unordered_set>
#include <utility>
#include <vector>

#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Entities/RaycastHit.h>
#include <OvPhysics/Settings/PhysicsSettings.h>
#include <OvTools/Eventing/Event.h>

class btDynamicsWorld;
class btDispatcher;
class btCollisionConfiguration;
class btBroadphaseInterface;
class btConstraintSolver;
class btRigidBody;
class btManifoldPoint;
struct btCollisionObjectWrapper;

namespace OvPhysics::Core
{
	/**
	* Main class of OvPhysics, it handles the creation of the physical world. It must be created
	* before any PhysicalObject to ensure PhysicalObject consideration
	*
	* Simulation is fixed-timestep: Update() accumulates the frame delta-time
	* and integrates the world in PhysicsSettings::fixedTimeStep increments
	* (at most PhysicsSettings::maxSubSteps per call). Collision/trigger
	* events detected during stepping are queued and dispatched *after* the
	* step, so event handlers can safely move/destroy bodies.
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
		* Destructor (unsubscribes from the static PhysicalObject events)
		*/
		virtual ~PhysicsEngine();

		/**
		* Simulate the physics. This method call is decomposed in 3 things:
		* - Pre-Update (Apply FTransforms to btTransforms, called once if at
		*   least one fixed step will run)
		* - Simulation (integrate the world in fixed steps)
		* - Post-Update (Apply the simulation results, btTransforms, to
		*   FTransforms, then dispatch the queued collision/trigger events)
		* This methods returns true if the call invoked at least one physics step
		*/
		bool Update(float p_deltaTime);

		/* Casts a ray against all Physical Object in the Scene and returns information on what was hit.
		 * p_direction is normalized internally, p_distance is expressed in world units.
		 * The optional filter mask restricts hits to objects whose collision group
		 * intersects it (-1 = all groups, default).
		 * @param p_origin
		 * @param p_direction
		 * @param p_distance
		 * @param p_filterMask
		 */
		std::optional<Entities::RaycastHit> Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance, int p_filterMask = -1);

		/* Casts a sphere along a ray (swept sphere) and returns information on what was hit.
		 * Same result semantics as Raycast.
		 * @param p_origin
		 * @param p_direction
		 * @param p_radius
		 * @param p_distance
		 * @param p_filterMask
		 */
		std::optional<Entities::RaycastHit> SphereCast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_radius, float p_distance, int p_filterMask = -1);

		/* Returns every physical object overlapping a sphere at the given position
		 * @param p_center
		 * @param p_radius
		 * @param p_filterMask
		 */
		std::vector<Entities::PhysicalObject*> OverlapSphere(OvMaths::FVector3 p_center, float p_radius, int p_filterMask = -1);

		/**
		* Defines the world gravity to apply (per-body gravity scales are re-applied)
		* @param p_gravity
		*/
		void SetGravity(const OvMaths::FVector3& p_gravity);

		/**
		* Returns the current world gravity
		*/
		OvMaths::FVector3 GetGravity() const;

		/**
		* Returns the settings this engine was created with
		*/
		const Settings::PhysicsSettings& GetSettings() const;

	private:
		enum class ECollisionEventType
		{
			COLLISION_START,
			COLLISION_STAY,
			TRIGGER_START,
			TRIGGER_STAY
		};

		struct PendingCollisionEvent
		{
			ECollisionEventType type;
			Entities::PhysicalObject* first = nullptr;
			Entities::PhysicalObject* second = nullptr;
		};

		void PreUpdate(float p_deltaTime);
		void PostUpdate();

		void ListenToPhysicalObjects();
		void UnlistenToPhysicalObjects();

		void Consider(Entities::PhysicalObject& p_toConsider);
		void Unconsider(Entities::PhysicalObject& p_toUnconsider);

		void Consider(btRigidBody& p_toConsider);
		void Unconsider(btRigidBody& p_toUnconsider);

		void ResetCollisionEvents();
		void DispatchPendingEvents();
		void DispatchStopEvents();
		void NotifyPairEvents(ECollisionEventType p_type, Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second);
		void QueueContact(Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second);
		bool IsAlive(Entities::PhysicalObject* p_object) const;

		static std::pair<Entities::PhysicalObject*, Entities::PhysicalObject*> NormalizePair(Entities::PhysicalObject* p_first, Entities::PhysicalObject* p_second);
		static bool CollisionCallback(btManifoldPoint& cp, const btCollisionObjectWrapper* obj1, int id1, int index1, const btCollisionObjectWrapper* obj2, int id2, int index2);
		void SetCollisionCallback();

	private:
		/* Bullet world */
		std::unique_ptr<btDynamicsWorld>			m_world;
		std::unique_ptr<btDispatcher>				m_dispatcher;
		std::unique_ptr<btCollisionConfiguration>	m_collisionConfig;
		std::unique_ptr<btBroadphaseInterface>	m_broadphase;
		std::unique_ptr<btConstraintSolver>		m_solver;

		Settings::PhysicsSettings	m_settings;
		OvMaths::FVector3			m_gravity;
		float						m_accumulator = 0.f;

		/* Normalized (min ptr, max ptr) object pairs currently in contact,
		 * mapped to "seen during the current step" (reset every Update) */
		std::map<std::pair<Entities::PhysicalObject*, Entities::PhysicalObject*>, bool>	m_collisionEvents;
		std::vector<PendingCollisionEvent>												m_pendingEvents;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>>					m_physicalObjects;
		std::unordered_set<Entities::PhysicalObject*>									m_liveObjects;

		/* Listener ids on the static PhysicalObject events (for unsubscription) */
		OvTools::Eventing::ListenerID m_createdListener = 0;
		OvTools::Eventing::ListenerID m_destroyedListener = 0;
		OvTools::Eventing::ListenerID m_considerListener = 0;
		OvTools::Eventing::ListenerID m_unconsiderListener = 0;

		/* Bullet's gContactAddedCallback is a process-wide function pointer
		 * with no user context: it routes to the engine currently stepping. */
		static PhysicsEngine* m_activeEngine;
	};
}
