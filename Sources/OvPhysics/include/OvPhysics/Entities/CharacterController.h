/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FVector3.h>

#include <OvPhysics/Settings/CharacterControllerSettings.h>

namespace physx
{
	class PxScene;
	class PxMaterial;
	class PxCapsuleController;
	class PxControllerManager;
	class PxRigidActor;
}

namespace OvPhysics::Entities
{
	/**
	* Kinematic capsule character controller (PhysX CCT).
	* The controller is moved by the game through Move (displacement), it never reacts to the
	* simulation by itself: it slides along the obstacles, steps over small ones and climbs the
	* slopes below its slope limit. Gravity and jumping are optional helpers driven by Move.
	*/
	class CharacterController
	{
	public:
		/**
		* Creates the character controller. The PhysicsEngine has to be created first.
		* @param p_settings
		*/
		CharacterController(const Settings::CharacterControllerSettings& p_settings);

		/**
		* Destructor (Releases the PhysX controller)
		*/
		~CharacterController();

		/**
		* CharacterController is not copyable
		*/
		CharacterController(const CharacterController&) = delete;
		CharacterController& operator=(const CharacterController&) = delete;

		/**
		* Moves the character by the given horizontal displacement (In world units), letting the
		* controller collide with the world. Gravity and the current vertical velocity (See Jump)
		* are applied on top of it. Returns true if the character is standing on something.
		* @param p_displacement
		* @param p_deltaTime
		*/
		bool Move(const OvMaths::FVector3& p_displacement, float p_deltaTime);

		/**
		* Teleports the character to the given world position
		* @param p_position
		*/
		void SetPosition(const OvMaths::FVector3& p_position);

		/**
		* Returns the world position of the character (Center of the capsule)
		*/
		OvMaths::FVector3 GetPosition() const;

		/**
		* Makes the character jump. Returns false if the character is not standing on the ground.
		*/
		bool Jump();

		/**
		* Enables or disables the character controller (Disabled controllers are released, and
		* recreated at the same position when enabled back)
		* @param p_enabled
		*/
		void SetEnabled(bool p_enabled);

		/**
		* Returns true if the character controller is enabled
		*/
		bool IsEnabled() const;

		/**
		* Returns true if the character is standing on something
		*/
		bool IsGrounded() const;

		/**
		* Returns the current vertical velocity of the character (Used by Jump and Move)
		*/
		float GetVerticalVelocity() const;

		/* Settings */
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
		* Bit set in the word2 of the filter data of the shape of a character controller.
		* The simulation filter shader uses it to discard the pairs of the characters: they
		* handle their own collisions through PxControllerFilters, and the dynamic bodies pass
		* through them. The triggers are not lost for all that: the engine queries the
		* triggers overlapping a character every step and reports them through the
		* CharacterTriggerStartEvent/Stay/Stop of the triggers (See PhysicalObject)
		*/
		static constexpr std::uint32_t kFilterFlag = 1u << 0;

		/**
		* Reapplies the collision filter data of every character controller (Used when the
		* collision matrix changes)
		*/
		static void RefilterControllers();

		/* Internal */
		static physx::PxScene* s_scene;
		static physx::PxControllerManager* s_controllerManager;
		static Settings::CollisionMatrix s_collisionMatrix;

		/**
		* Returns the character controllers that are alive (The engine uses it to query the
		* triggers overlapping them)
		*/
		static const std::vector<CharacterController*>& GetControllers();

		/**
		* Returns the PhysX actor of the controller (nullptr if the controller is disabled)
		*/
		physx::PxRigidActor* GetActor() const;

	private:
		bool CreateController();
		void ReleaseController();
		void RecreateController();

		/**
		* Defines the filter data of the shape of the controller (Collision layer + character
		* flag), so that the shape is not a layer-less ghost for the scene queries
		*/
		void ApplyFilterData();

		static std::vector<CharacterController*> s_controllers;

	private:
		Settings::CharacterControllerSettings m_settings;
		physx::PxCapsuleController* m_controller = nullptr;
		physx::PxMaterial* m_material = nullptr;
		OvMaths::FVector3 m_position = OvMaths::FVector3::Zero;
		float m_verticalVelocity = 0.0f;
		bool m_grounded = false;
		bool m_enabled = true;
	};
}
