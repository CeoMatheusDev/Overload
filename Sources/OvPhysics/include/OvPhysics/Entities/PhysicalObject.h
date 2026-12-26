/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <cstdint>
#include <vector>

#include <OvMaths/FTransform.h>
#include <OvTools/Eventing/Event.h>
#include <OvPhysics/Entities/ContactInfo.h>
#include <OvPhysics/Settings/BodySettings.h>
#include <OvPhysics/Settings/CollisionMatrix.h>
#include <OvPhysics/Settings/ShapeSettings.h>

namespace OvPhysics::Core { class PhysicsEngine; }

namespace physx
{
	class PxPhysics;
	class PxTolerancesScale;
	class PxActor;
	class PxRigidActor;
	class PxRigidDynamic;
	class PxShape;
	class PxMaterial;
}

namespace OvPhysics::Entities
{
	class Joint;
	class CharacterController;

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
		* @param p_shapeType
		* @param p_transform
		*/
		PhysicalObject(OvMaths::FTransform& p_transform);

		/**
		* PhysicalObject destructor (Free memory if the transform is internally managed)
		*/
		virtual ~PhysicalObject();

		/**
		* Add a force to the physical object
		* @param p_force
		*/
		void AddForce(const OvMaths::FVector3& p_force);

		/**
		* Add an impulse to the physical object
		* @param p_impulse
		*/
		void AddImpulse(const OvMaths::FVector3& p_impulse);

		/**
		* Clear forces
		*/
		void ClearForces();

		/**
		* Returns the mass of the physical object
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
		float GetFriction()	const;

		/**
		* Returns the linear velocity of the physical object
		*/
		OvMaths::FVector3 GetLinearVelocity() const;

		/**
		* Returns the angular of the physical object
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
		* Returns true if the shape of this object can be used as a trigger.
		* Triangle meshes for instance cannot be trigger shapes in PhysX.
		*/
		virtual bool SupportsTrigger() const;

		/**
		* Returns true if the physical object is kinematic
		*/
		bool IsKinematic() const;

		/**
		* Returns true if the physical object is static (Infinite mass, never moves)
		*/
		bool IsStatic() const;

		/**
		* Returns the current activation state
		*/
		EActivationState GetActivationState() const;

		/**
		* Returns the collision layer of the physical object
		*/
		std::uint32_t GetLayer() const;

		/**
		* Returns a reference to the transform of the physical object
		*/
		OvMaths::FTransform& GetTransform();

		/**
		* Defines a new mass for the physical object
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
		* @param p_mass
		*/
		void SetFriction(float p_friction);

		/**
		* Defines a new linear velocity for the physical object
		* @param p_linearVelocity
		*/
		void SetLinearVelocity(const OvMaths::FVector3& p_linearVelocity);

		/**
		* Defines a new angular velocity for the physical object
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
		* Defines if the physical object should be kinematic or not
		* @param p_kinematic
		*/
		void SetKinematic(bool p_kinematic);

		/**
		* Defines the new activation state for the physical object
		* @param p_activationState
		*/
		void SetActivationState(EActivationState p_activationState);

		/**
		* Defines the collision layer of the physical object
		* @param p_layer
		*/
		void SetLayer(std::uint32_t p_layer);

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
		* Adds an additional shape to the physical object (Compound collider).
		* The shape of the component (Box, Sphere, ...) remains the main shape of the object.
		* Returns the id of the new shape (0 means that the shape could not be created).
		* @param p_shapeSettings
		*/
		std::uint32_t AddShape(const Settings::ShapeSettings& p_shapeSettings);

		/**
		* Removes an additional shape of the physical object
		* @param p_shapeId
		*/
		void RemoveShape(std::uint32_t p_shapeId);

		/**
		* Defines the settings of an additional shape of the physical object
		* @param p_shapeId
		* @param p_shapeSettings
		*/
		void SetShape(std::uint32_t p_shapeId, const Settings::ShapeSettings& p_shapeSettings);

		/**
		* Returns true if the physical object owns an additional shape with the given id
		* @param p_shapeId
		*/
		bool HasShape(std::uint32_t p_shapeId) const;

		/**
		* Returns the settings of an additional shape (nullptr if the shape does not exist)
		* @param p_shapeId
		*/
		const Settings::ShapeSettings* GetShape(std::uint32_t p_shapeId) const;

		/**
		* Returns the ids of the additional shapes of the physical object
		*/
		std::vector<std::uint32_t> GetShapeIds() const;

		/**
		* Returns the amount of shapes of the physical object (Main shape included)
		*/
		std::uint32_t GetShapeCount() const;

	protected:
		void Init();
		void RecreateBody();
		void ApplyInertia();

		/**
		* Creates the PhysX shape (Called when the body is created)
		*/
		virtual void CreateShape() = 0;

		/**
		* Updates the shape geometry from the current size and scale
		*/
		virtual void UpdateShapeGeometry() = 0;

		/**
		* Applies a new local scaling to the shape
		* @param p_scaling
		*/
		virtual void SetLocalScaling(const OvMaths::FVector3& p_scaling);

		/**
		* Returns true if the shape of this object can be simulated as a dynamic body.
		* Triangle meshes for instance are only supported as static geometry by PhysX.
		*/
		virtual bool SupportsDynamicSimulation() const;


		/* Internal */
		void CreateBody(const Settings::BodySettings& p_bodySettings);
		Settings::BodySettings DestroyBody();

		/**
		* Returns the PhysX actor of this physical object (nullptr if it has none)
		*/
		physx::PxRigidActor* GetActor() const;

		/**
		* Returns the tolerances scale used by the physics SDK (Needed by the cooking and the joints)
		*/
		static const physx::PxTolerancesScale& GetTolerancesScale();

		/**
		* Applies the collision layer of the physical object (and the collision matrix) to its shape
		*/
		void ApplyCollisionFilter();

		void Consider();
		void Unconsider();

	private:
		bool IsBodyInScene() const;

		void ApplyVelocityFactors();

		/* Needed by the physics engine */
		physx::PxRigidDynamic&	GetBody();

		/* Joints are notified when the body is destroyed so that they do not keep a stale handle */
		friend class Joint;
		void RegisterJoint(Joint& p_joint);
		void UnregisterJoint(Joint& p_joint);

		/* Compound shapes */
		struct ExtraShape
		{
			std::uint32_t id = 0;
			Settings::ShapeSettings settings;
			physx::PxShape* shape = nullptr;
		};

		physx::PxShape* CreateExtraShape(const Settings::ShapeSettings& p_shapeSettings) const;
		void ApplyExtraShapeGeometry(physx::PxShape& p_shape, const Settings::ShapeSettings& p_shapeSettings) const;
		void ApplyShapeFilter(physx::PxShape& p_shape) const;
		void ApplyShapeFlags(physx::PxShape& p_shape) const;
		void AttachExtraShapes();
		void UpdateExtraShapes();
		void					UpdatePhysicsTransform();
		void					UpdateFTransform();

	public:
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStartEvent;
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStayEvent;
		OvTools::Eventing::Event<PhysicalObject&>			CollisionStopEvent;

		/* Same events as above, with the details of the contact (Point, normal and impulse) */
		OvTools::Eventing::Event<PhysicalObject&, const ContactInfo&>	ContactStartEvent;
		OvTools::Eventing::Event<PhysicalObject&, const ContactInfo&>	ContactStayEvent;
		OvTools::Eventing::Event<PhysicalObject&, const ContactInfo&>	ContactStopEvent;

		OvTools::Eventing::Event<PhysicalObject&>			TriggerStartEvent;
		OvTools::Eventing::Event<PhysicalObject&>			TriggerStayEvent;
		OvTools::Eventing::Event<PhysicalObject&>			TriggerStopEvent;

		/*
		* Character controllers are not physical objects, and their pairs are never simulated (A
		* character handles its own collisions through scene queries). The engine therefore
		* queries the triggers overlapping a character every step, and reports them here. Those
		* events are only invoked on triggers, and they respect the collision layers.
		*/
		OvTools::Eventing::Event<CharacterController&>		CharacterTriggerStartEvent;
		OvTools::Eventing::Event<CharacterController&>		CharacterTriggerStayEvent;
		OvTools::Eventing::Event<CharacterController&>		CharacterTriggerStopEvent;

	private:
		/* Transform stuff */
		OvMaths::FTransform* const		m_transform;
		const bool						m_internalTransform;

		/* Settings */
		float						m_mass = 1.f;
		bool						m_kinematic = false;
		bool						m_trigger = false;
		bool						m_enabled = true;
		bool						m_considered = false;
		bool						m_destroying = false;
		std::uint32_t				m_layer = 0;
		ECollisionDetectionMode		m_collisionMode = ECollisionDetectionMode::DISCRETE;
		EActivationState			m_activationState = EActivationState::ALWAYS_ACTIVE;
		OvMaths::FVector3			m_linearFactor = OvMaths::FVector3::One;
		OvMaths::FVector3			m_angularFactor = OvMaths::FVector3::One;
		float						m_defaultSleepThreshold = 0.f;

		/* Other */
		std::any m_userData;
		OvMaths::FVector3 m_previousScale = { 0.0f, 0.0f, 0.0f };
		static OvTools::Eventing::Event<PhysicalObject&>	CreatedEvent;
		static OvTools::Eventing::Event<PhysicalObject&>	DestroyedEvent;
		static OvTools::Eventing::Event<physx::PxRigidActor&>	ConsiderEvent;
		static OvTools::Eventing::Event<physx::PxRigidActor&>	UnconsiderEvent;

	protected:
		std::vector<Joint*>			m_joints;
		std::vector<ExtraShape>		m_extraShapes;
		std::uint32_t				m_nextShapeId = 1;

		OvMaths::FVector3			m_scale = OvMaths::FVector3::One;

		/* PhysX relatives */
		static physx::PxPhysics* s_physics;
		static physx::PxTolerancesScale s_tolerancesScale;
		static Settings::CollisionMatrix s_collisionMatrix;
		physx::PxRigidActor* m_actor = nullptr;
		physx::PxRigidDynamic* m_body = nullptr;
		physx::PxShape* m_shape = nullptr;
		physx::PxMaterial* m_material = nullptr;
	};
}
