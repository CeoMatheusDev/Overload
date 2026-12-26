/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FQuaternion.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Settings/ShapeSettings.h>

#include "OvCore/ECS/Components/AComponent.h"

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Base class for any physical object
	*/
	class CPhysicalObject : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalObject(ECS::Actor& p_owner);

		/**
		* Add a force to the rigidbody
		* @param p_force
		*/
		void AddForce(const OvMaths::FVector3& p_force);

		/**
		* Add an impulse to the rigidbody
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
		OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode GetCollisionDetectionMode() const;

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
		* Returns true if the physical object is kinematic
		*/
		bool IsKinematic() const;

		/**
		* Returns the current activation state
		*/
		OvPhysics::Entities::PhysicalObject::EActivationState GetActivationState() const;

		/**
		* Returns the collision layer of the physical object
		*/
		std::uint32_t GetLayer() const;

		/**
		* Defines a new mass for the physical object
		* @param p_mass
		*/
		void SetMass(float p_mass);

		/**
		* Defines a new collision detection mode for the physical object
		* @param p_mode
		*/
		void SetCollisionDetectionMode(OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode p_mode);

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
		void SetActivationState(OvPhysics::Entities::PhysicalObject::EActivationState p_activationState);

		/**
		* Defines the collision layer of the physical object
		* @param p_layer
		*/
		void SetLayer(std::uint32_t p_layer);

		/**
		* Returns the underlying physics object (Used by the joints and the colliders)
		*/
		OvPhysics::Entities::PhysicalObject& GetPhysicsObject() const;

		/**
		* Adds a box shape to the physical object (Compound collider)
		* @param p_size Half extents of the box
		* @param p_position Local position of the shape
		* @param p_rotation Local rotation of the shape
		*/
		std::uint32_t AddBoxShape(const OvMaths::FVector3& p_size, const OvMaths::FVector3& p_position = OvMaths::FVector3::Zero, const OvMaths::FQuaternion& p_rotation = OvMaths::FQuaternion::Identity);

		/**
		* Adds a sphere shape to the physical object (Compound collider)
		* @param p_radius
		* @param p_position Local position of the shape
		*/
		std::uint32_t AddSphereShape(float p_radius, const OvMaths::FVector3& p_position = OvMaths::FVector3::Zero);

		/**
		* Adds a capsule shape to the physical object (Compound collider)
		* @param p_radius
		* @param p_height Distance between the two sphere centers
		* @param p_position Local position of the shape
		*/
		std::uint32_t AddCapsuleShape(float p_radius, float p_height, const OvMaths::FVector3& p_position = OvMaths::FVector3::Zero);

		/**
		* Removes one of the additional shapes of the physical object
		* @param p_shapeId
		*/
		void RemoveShape(std::uint32_t p_shapeId);

		/**
		* Returns true if the physical object owns an additional shape with the given id
		* @param p_shapeId
		*/
		bool HasShape(std::uint32_t p_shapeId) const;

		/**
		* Returns the settings of an additional shape (nullptr if it does not exist)
		* @param p_shapeId
		*/
		const OvPhysics::Settings::ShapeSettings* GetShape(std::uint32_t p_shapeId) const;

		/**
		* Returns the ids of the additional shapes of the physical object
		*/
		std::vector<std::uint32_t> GetShapeIds() const;

		/**
		* Defines the local position of an additional shape
		* @param p_shapeId
		* @param p_position
		*/
		void SetShapePosition(std::uint32_t p_shapeId, const OvMaths::FVector3& p_position);

		/**
		* Defines the local rotation of an additional shape
		* @param p_shapeId
		* @param p_rotation
		*/
		void SetShapeRotation(std::uint32_t p_shapeId, const OvMaths::FQuaternion& p_rotation);

		/**
		* Defines the half extents of a box shape
		* @param p_shapeId
		* @param p_size
		*/
		void SetShapeSize(std::uint32_t p_shapeId, const OvMaths::FVector3& p_size);

		/**
		* Defines the radius of a sphere or of a capsule shape
		* @param p_shapeId
		* @param p_radius
		*/
		void SetShapeRadius(std::uint32_t p_shapeId, float p_radius);

		/**
		* Defines the height of a capsule shape
		* @param p_shapeId
		* @param p_height
		*/
		void SetShapeHeight(std::uint32_t p_shapeId, float p_height);

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;

	protected:
		template <typename T> T& GetPhysicalObjectAs() const { return *static_cast<T*>(m_physicalObject.get()); }
		void Init();
		void BindListener();

	private:
		virtual void OnEnable() override;
		virtual void OnDisable() override;

	public:
		OvTools::Eventing::Event<CPhysicalObject&> CollisionEnterEvent;
		OvTools::Eventing::Event<CPhysicalObject&> CollisionStayEvent;
		OvTools::Eventing::Event<CPhysicalObject&> CollisionExitEvent;

		/* Same events as above, with the details of the contact (Point, normal and impulse) */
		OvTools::Eventing::Event<CPhysicalObject&, const OvPhysics::Entities::ContactInfo&> ContactEnterEvent;
		OvTools::Eventing::Event<CPhysicalObject&, const OvPhysics::Entities::ContactInfo&> ContactStayEvent;
		OvTools::Eventing::Event<CPhysicalObject&, const OvPhysics::Entities::ContactInfo&> ContactExitEvent;

		OvTools::Eventing::Event<CPhysicalObject&> TriggerEnterEvent;
		OvTools::Eventing::Event<CPhysicalObject&> TriggerStayEvent;
		OvTools::Eventing::Event<CPhysicalObject&> TriggerExitEvent;

	protected:
		std::unique_ptr<OvPhysics::Entities::PhysicalObject> m_physicalObject;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CPhysicalObject>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CPhysicalObject";
	};
}