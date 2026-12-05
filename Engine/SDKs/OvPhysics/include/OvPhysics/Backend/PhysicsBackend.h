/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <memory>
#include <vector>

#include <OvMaths/FQuaternion.h>
#include <OvMaths/FVector3.h>
#include <OvPhysics/Settings/BodySettings.h>
#include <OvPhysics/Settings/PhysicsSettings.h>

namespace OvPhysics::Backend
{
	using OvPhysics::Settings::BodySettings;
	using OvPhysics::Settings::PhysicsSettings;

	/**
	* Describes a collision shape in a backend agnostic way. The dimensions are
	* always expressed in the shape's local space, before scaling.
	*/
	struct ShapeDesc
	{
		enum class EType
		{
			BOX,
			SPHERE,
			CAPSULE
		};

		EType type = EType::BOX;
		OvMaths::FVector3 halfExtents = { 0.5f, 0.5f, 0.5f };
		float radius = 0.5f;
		float height = 0.5f;
		OvMaths::FVector3 scaling = { 1.0f, 1.0f, 1.0f };
	};

	/**
	* Backend agnostic rigid body. All the operations needed by PhysicalObject
	* are exposed here, and are implemented by the Bullet and PhysX backends.
	*/
	class IPhysicsBody
	{
	public:
		virtual ~IPhysicsBody() = default;

		virtual void ApplyForce(const OvMaths::FVector3& p_force) = 0;
		virtual void ApplyImpulse(const OvMaths::FVector3& p_impulse) = 0;
		virtual void ClearForces() = 0;

		virtual float GetBounciness() const = 0;
		virtual float GetFriction() const = 0;
		virtual OvMaths::FVector3 GetLinearVelocity() const = 0;
		virtual OvMaths::FVector3 GetAngularVelocity() const = 0;
		virtual OvMaths::FVector3 GetLinearFactor() const = 0;
		virtual OvMaths::FVector3 GetAngularFactor() const = 0;
		virtual int GetActivationState() const = 0;

		virtual void SetActivationState(int p_state) = 0;
		virtual void SetBounciness(float p_bounciness) = 0;
		virtual void SetFriction(float p_friction) = 0;
		virtual void SetLinearVelocity(const OvMaths::FVector3& p_velocity) = 0;
		virtual void SetAngularVelocity(const OvMaths::FVector3& p_velocity) = 0;
		virtual void SetLinearFactor(const OvMaths::FVector3& p_factor) = 0;
		virtual void SetAngularFactor(const OvMaths::FVector3& p_factor) = 0;
		virtual void SetMass(float p_mass) = 0;
		virtual void SetTrigger(bool p_trigger) = 0;
		virtual void SetCollisionDetectionMode(bool p_continuous) = 0;
		virtual void SetTransform(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation) = 0;

		virtual void GetTransform(OvMaths::FVector3& p_position, OvMaths::FQuaternion& p_rotation) const = 0;

		virtual void SetUserPointer(void* p_userPointer) = 0;
		virtual void* GetUserPointer() const = 0;
	};

	/**
	* Backend agnostic physics world.
	*/
	class IPhysicsWorld
	{
	public:
		enum class EContactPhase
		{
			START,
			STAY,
			STOP
		};

		struct RaycastResult
		{
			void* first = nullptr;
			std::vector<void*> objects;
		};

		using ContactHandler = std::function<void(void*, void*, EContactPhase)>;

		virtual ~IPhysicsWorld() = default;

		virtual void SetGravity(const OvMaths::FVector3& p_gravity) = 0;
		virtual OvMaths::FVector3 GetGravity() const = 0;

		virtual void Step(float p_deltaTime) = 0;

		virtual std::unique_ptr<IPhysicsBody> CreateBody(
			const ShapeDesc& p_shape,
			const OvMaths::FVector3& p_position,
			const OvMaths::FQuaternion& p_rotation,
			const BodySettings& p_settings,
			float p_mass,
			bool p_kinematic
		) = 0;

		virtual void AddBody(IPhysicsBody& p_body) = 0;
		virtual void RemoveBody(IPhysicsBody& p_body) = 0;

		virtual RaycastResult Raycast(
			const OvMaths::FVector3& p_origin,
			const OvMaths::FVector3& p_direction,
			float p_distance
		) = 0;

		virtual void SetContactHandler(ContactHandler p_handler) = 0;
	};

	/**
	* The active world is set by PhysicsEngine and used by PhysicalObject when it
	* needs to create or recreate its body.
	*/
	inline IPhysicsWorld*& ActiveWorld()
	{
		static IPhysicsWorld* world = nullptr;
		return world;
	}

#if defined(OVPHYSICS_BULLET)
	std::unique_ptr<IPhysicsWorld> CreateBulletWorld(const PhysicsSettings& p_settings);
#endif

#if defined(OVPHYSICS_PHYSX)
	std::unique_ptr<IPhysicsWorld> CreatePhysXWorld(const PhysicsSettings& p_settings);
#endif
}