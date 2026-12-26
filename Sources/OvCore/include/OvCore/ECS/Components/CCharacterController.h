/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <memory>

#include <OvMaths/FVector3.h>

#include "OvCore/ECS/Components/AComponent.h"

namespace OvPhysics::Entities { class CharacterController; }
namespace OvPhysics::Settings { struct CharacterControllerSettings; }

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Kinematic capsule character controller (PhysX CCT).
	* The character slides along the obstacles, steps over small ones, climbs the slopes below its
	* slope limit, is affected by gravity and can jump. It is moved through SetMovement (Called by
	* the game every frame) or manually through Move. The owner transform is kept in sync with the
	* controller, so the actor can be rendered (And followed by the camera) like any other actor.
	*/
	class CCharacterController : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CCharacterController(ECS::Actor& p_owner);

		/**
		* Destructor
		*/
		~CCharacterController();

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Defines the horizontal movement of the character for the next physics frames.
		* The vector is normalized then scaled by the speed of the component, so a zero vector
		* stops the character.
		* @param p_direction
		*/
		void SetMovement(const OvMaths::FVector3& p_direction);

		/**
		* Returns the horizontal movement of the character
		*/
		OvMaths::FVector3 GetMovement() const;

		/**
		* Moves the character immediately (Displacement in world units)
		* @param p_displacement
		* @param p_deltaTime
		*/
		void Move(const OvMaths::FVector3& p_displacement, float p_deltaTime);

		/**
		* Makes the character jump (Does nothing if the character is not grounded)
		*/
		void Jump();

		/**
		* Teleports the character to the given world position
		* @param p_position
		*/
		void Teleport(const OvMaths::FVector3& p_position);

		/**
		* Returns the world position of the character (Center of the capsule)
		*/
		OvMaths::FVector3 GetPosition() const;

		/**
		* Returns true if the character is standing on something
		*/
		bool IsGrounded() const;

		/* Parameters */
		float GetRadius() const;
		float GetHeight() const;
		float GetSlopeLimit() const;
		float GetStepOffset() const;
		float GetGravity() const;
		float GetJumpHeight() const;
		float GetSpeed() const;
		std::uint32_t GetLayer() const;

		void SetRadius(float p_radius);
		void SetHeight(float p_height);
		void SetSlopeLimit(float p_slopeLimit);
		void SetStepOffset(float p_stepOffset);
		void SetGravity(float p_gravity);
		void SetJumpHeight(float p_jumpHeight);
		void SetSpeed(float p_speed);
		void SetLayer(std::uint32_t p_layer);

		/**
		* Called every physics frame (Applies the movement, the gravity and syncs the transform)
		* @param p_deltaTime
		*/
		virtual void OnFixedUpdate(float p_deltaTime) override;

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

	private:
		virtual void OnEnable() override;
		virtual void OnDisable() override;

	private:
		void BuildSettings(OvPhysics::Settings::CharacterControllerSettings& p_settings) const;
		void SyncTransformFromController();
		void SyncControllerFromTransform();

	private:
		std::unique_ptr<OvPhysics::Entities::CharacterController> m_controller;
		OvMaths::FVector3 m_movement = OvMaths::FVector3::Zero;
		OvMaths::FVector3 m_lastPosition = OvMaths::FVector3::Zero;
		float m_radius = 0.5f;
		float m_height = 1.0f;
		float m_slopeLimit = 45.0f;
		float m_stepOffset = 0.3f;
		float m_gravity = -9.81f;
		float m_jumpHeight = 1.0f;
		float m_speed = 5.0f;
		std::uint32_t m_layer = 0;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CCharacterController>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CCharacterController";
	};
}
