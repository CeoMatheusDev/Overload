/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <memory>

#include <OvMaths/FTransform.h>
#include <OvTools/Eventing/Event.h>
#include <OvPhysics/Settings/BodySettings.h>

namespace OvPhysics::Core { class PhysicsEngine; }

class btCollisionShape;
class btRigidBody;
class btMotionState;

namespace OvPhysics::Entities
{
	/**
	* Base class for any entity that is physical
	*/
	class PhysicalObject
	{
	public:
		friend class OvPhysics::Core::PhysicsEngine;

		/**
		* Defines some collision detection modes that a physical object can have
		*/
		enum class ECollisionDetectionMode
		{
			DISCRETE,
			CONTINUOUS
		};

		/**
		* Defines some activation states that a physical object can have
		* (Values mirror Bullet's activation states)
		*/
		enum class EActivationState
		{
			ACTIVE				= 1,
			SLEEPING			= 2,
			LOOKING_FOR_SLEEP	= 3,
			ALWAYS_ACTIVE		= 4,
			ALWAYS_SLEEPING		= 5
		};

		/**
		* PhysicalObject constructor (Internal transform management)
		*/
		PhysicalObject();

		/**
		* PhysicalObject constructor (External transform management)
		* @param p_transform
		*/
		PhysicalObject(OvMaths::FTransform& p_transform);

		/**
		* PhysicalObject destructor (Free memory if the transform is internally managed)
		*/
		virtual ~PhysicalObject();

		/**
		* Add a force to the physical object (wakes the body up)
		* @param p_force
		*/
		void AddForce(const OvMaths::FVector3& p_force);

		/**
		* Add a torque to the physical object (wakes the body up)
		* @param p_torque
		*/
		void AddTorque(const OvMaths::FVector3& p_torque);

		/**
		* Add an impulse to the physical object (wakes the body up)
		* @param p_impulse
		*/
		void AddImpulse(const OvMaths::FVector3& p_impulse);

		/**
		* Add an impulse at a given world position to the physical object (wakes the body up)
		* @param p_impulse
		* @param p_worldPosition
		*/
		void AddImpulseAtPosition(const OvMaths::FVector3& p_impulse, const OvMaths::FVector3& p_worldPosition);

		/**
		* Wake the physical object up (unless it is ALWAYS_SLEEPING)
		*/
		void WakeUp();

		/**
		* Clear forces
		*/
		void ClearForces();

		/**
		* Returns the mass of the physical object (<= 0 means static/immovable, unless kinematic)
		*/
		float GetMass() const;

		/**
		* Returns the collision detection mode of the physical object
		*/
		const ECollisionDetectionMode& GetCollisionDetectionMode() const;

		/**
		* Returns the bounciness of the physical object
		*/
		float GetBounciness() const;

		/**
		* Returns the friction of the physical object
		*/
		float GetFriction() const;

		/**
		* Returns the linear damping of the physical object (0 = no damping, 1 = full damping)
		*/
		float GetLinearDamping() const;

		/**
		* Returns the angular damping of the physical object (0 = no damping, 1 = full damping)
		*/
		float GetAngularDamping() const;

		/**
		* Returns the gravity scale of the physical object (multiplier of the world gravity)
		*/
		float GetGravityScale() const;

		/**
		* Returns the collision group of the physical object (broadphase filter bits)
		*/
		int GetCollisionGroup() const;

		/**
		* Returns the collision mask of the physical object (broadphase filter bits)
		*/
		int GetCollisionMask() const;

		/**
		* Returns the linear velocity of the physical object
		*/
		OvMaths::FVector3 GetLinearVelocity() const;

		/**
		* Returns the angular velocity of the physical object
		*/
		OvMaths::FVector3 GetAngularVelocity() const;

		/**
		* Returns the linear factor of the physical object
		*/
		OvMaths::FVector3 GetLinearFactor()	const;

		/**
		* Returns the angular factor of the physical object
		*/
		OvMaths::FVector3 GetAngularFactor() const;

		/**
		* Returns true if the physical object is a trigger
		*/
		bool IsTrigger() const;

		/**
		* Returns true if the physical object is kinematic
		*/
		bool IsKinematic() const;

		/**
		* Returns true if the physical object is currently sleeping
		*/
		bool IsSleeping() const;

		/**
		* Returns true if the physical object is immovable (mass <= 0 or static plane shape)
		*/
		bool IsImmovable() const;

		/**
		* Returns the current activation state
		*/
		EActivationState GetActivationState() const;

		/**
		* Returns a reference to the transform of the physical object
		*/
		OvMaths::FTransform& GetTransform();

		/**
		* Defines a new mass for the physical object (0 or negative means static/immovable)
		* @param p_mass
		*/
		void SetMass(float p_mass);

		/**
		* Defines a new collision detection mode for the physical object
		* @param p_mode
		*/
		void SetCollisionDetectionMode(ECollisionDetectionMode p_mode);

		/**
		* Defines a new bounciness for the physical object
		* @param p_bounciness
		*/
		void SetBounciness(float p_bounciness);

		/**
		* Defines a new friction for the physical object
		* @param p_friction
		*/
		void SetFriction(float p_friction);

		/**
		* Defines a new linear damping for the physical object (clamped to [0, 1])
		* @param p_linearDamping
		*/
		void SetLinearDamping(float p_linearDamping);

		/**
		* Defines a new angular damping for the physical object (clamped to [0, 1])
		* @param p_angularDamping
		*/
		void SetAngularDamping(float p_angularDamping);

		/**
		* Defines a new gravity scale for the physical object (clamped to >= 0)
		* @param p_gravityScale
		*/
		void SetGravityScale(float p_gravityScale);

		/**
		* Defines a new collision group for the physical object (broadphase filter bits).
		* If the body is already in the world, it is removed and re-added so the
		* broadphase picks the new filter up (contacts are recomputed).
		* @param p_group
		*/
		void SetCollisionGroup(int p_group);

		/**
		* Defines a new collision mask for the physical object (broadphase filter bits).
		* If the body is already in the world, it is removed and re-added so the
		* broadphase picks the new filter up (contacts are recomputed).
		* @param p_mask
		*/
		void SetCollisionMask(int p_mask);

		/**
		* Defines a new linear velocity for the physical object (wakes the body up)
		* @param p_linearVelocity
		*/
		void SetLinearVelocity(const OvMaths::FVector3& p_linearVelocity);

		/**
		* Defines a new angular velocity for the physical object (wakes the body up)
		* @param p_angularVelocity
		*/
		void SetAngularVelocity(const OvMaths::FVector3& p_angularVelocity);

		/**
		* Defines a new linear factor for the physical object
		* @param p_linearFactor
		*/
		void SetLinearFactor(const OvMaths::FVector3& p_linearFactor);

		/**
		* Defines a new angular factor for the physical object
		* @param p_angularFactor
		*/
		void SetAngularFactor(const OvMaths::FVector3& p_angularFactor);

		/**
		* Defines if the physical object should be a trigger or not
		* @param p_trigger
		*/
		void SetTrigger(bool p_trigger);

		/**
		* Defines if the physical object should be kinematic or not.
		* This toggles Bullet's kinematic flag and mass in place: the body is
		* NOT recreated, so contacts, velocities and other settings are preserved.
		* While kinematic, the implied velocity is derived from the transform
		* movement so kinematic platforms properly carry/push dynamic bodies.
		* @param p_kinematic
		*/
		void SetKinematic(bool p_kinematic);

		/**
		* Defines the new activation state for the physical object.
		* The state is remembered and re-applied when the body is recreated.
		* @param p_activationState
		*/
		void SetActivationState(EActivationState p_activationState);

		/**
		* Defines if the physical object should be enabled or not
		* @param p_enabled
		*/
		void SetEnabled(bool p_enabled);

		/**
		* Returns true if the physical object is enabled
		*/
		bool IsEnabled() const;

		/**
		* Returns the user data associated to this physical object instance
		*/
		template <typename T> T		GetUserData() const		{ return std::any_cast<T>(m_userData); }

		/**
		* Defines the user data associated to this physical object instance
		* @param p_data
		*/
		template <typename T> void	SetUserData(T p_data)	{ m_userData = p_data; }

		/**
		* Returns true if user data of type T is associated to this physical object
		*/
		template <typename T> bool HasUserData() const		{ return m_userData.type() == typeid(T); }

	protected:
		void Init();
		void RecreateBody();
		void ApplyInertia();
		virtual void SetLocalScaling(const OvMaths::FVector3& p_scaling) = 0;
		void Consider();
		void Unconsider();

	private:
		/* Internal */
		void CreateBody(const Settings::BodySettings& p_bodySettings);
		Settings::BodySettings DestroyBody();
		OvMaths::FVector3 CalculateInertia() const;
		void ApplyCollisionDetectionMode();
		void ApplyActivationState();
		void SetWorldGravity(const OvMaths::FVector3& p_gravity);
		void SetDefaultActivationState(EActivationState p_activationState);
		void WakeUpBody();

		/* Needed by the physics engine */
		btRigidBody&			GetBody();
		void					UpdateBtTransform(float p_deltaTime);
		void					UpdateFTransform();

	public:
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStartEvent;
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStayEvent;
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStopEvent;

		OvTools::Eventing::Event<PhysicalObject&>			TriggerStartEvent;
		OvTools::Eventing::Event<PhysicalObject&>			TriggerStayEvent;
		OvTools::Eventing::Event<PhysicalObject&>			TriggerStopEvent;

	private:
		/* Transform stuff */
		std::unique_ptr<OvMaths::FTransform>	m_internalTransformStorage;
		OvMaths::FTransform* const				m_transform;
		const bool								m_internalTransform;

		/* Settings */
		float					m_mass = 1.f;
		bool					m_kinematic = false;
		bool					m_trigger = false;
		bool					m_enabled = true;
		bool					m_considered = false;
		ECollisionDetectionMode	m_collisionMode = ECollisionDetectionMode::DISCRETE;
		EActivationState		m_activationState = EActivationState::ACTIVE;
		float					m_bounciness = 0.f;
		float					m_friction = 0.5f;
		float					m_linearDamping = 0.04f;
		float					m_angularDamping = 0.1f;
		float					m_gravityScale = 1.f;
		int						m_collisionGroup = 1;	/* btBroadphaseProxy::DefaultFilter */
		int						m_collisionMask = -1;	/* btBroadphaseProxy::AllFilter */
		OvMaths::FVector3		m_worldGravity = { 0.0f, -9.81f, 0.0f };

		/* Other */
		std::any			m_userData;
		OvMaths::FVector3	m_previousScale = { 1.0f, 1.0f, 1.0f };
		OvMaths::FVector3	m_previousWorldPosition = OvMaths::FVector3::Zero;
		OvMaths::FQuaternion	m_previousWorldRotation = OvMaths::FQuaternion::Identity;
		bool				m_hasPreviousTransform = false;
		static OvTools::Eventing::Event<PhysicalObject&>	CreatedEvent;
		static OvTools::Eventing::Event<PhysicalObject&>	DestroyedEvent;
		static OvTools::Eventing::Event<btRigidBody&>		ConsiderEvent;
		static OvTools::Eventing::Event<btRigidBody&>		UnconsiderEvent;

		/* Bullet relatives */
		std::unique_ptr<btMotionState>		m_motion;
		std::unique_ptr<btRigidBody>			m_body;

	protected:
		std::unique_ptr<btCollisionShape>	m_shape;
	};
}
