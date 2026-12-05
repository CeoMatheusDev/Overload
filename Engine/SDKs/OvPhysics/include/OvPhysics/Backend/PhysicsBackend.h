/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>
#include <set>
#include <utility>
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

		using ContactPair = std::pair<void*, void*>;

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

		void SetContactHandler(ContactHandler p_handler)
		{
			m_contactHandler = std::move(p_handler);
		}

		/**
		* Drops every contact involving an object that is being destroyed, so that
		* no further event can reference it.
		*/
		virtual void Forget(void* p_userPointer)
		{
			EraseContacts(m_activeContacts, p_userPointer);
		}

	protected:
		static ContactPair MakeContactPair(void* p_a, void* p_b)
		{
			if (std::less<void*>()(p_b, p_a))
			{
				std::swap(p_a, p_b);
			}
			return { p_a, p_b };
		}

		static void EraseContacts(std::set<ContactPair>& p_contacts, void* p_userPointer)
		{
			std::erase_if(p_contacts, [p_userPointer](const ContactPair& p_pair) {
				return p_pair.first == p_userPointer || p_pair.second == p_userPointer;
			});
		}

		/**
		* Compares the pairs touching after a step with the previous ones and emits
		* START, STAY and STOP. Handlers are allowed to destroy objects: Forget()
		* removes their pairs, which are then skipped.
		*/
		void DispatchContacts(const std::set<ContactPair>& p_touching)
		{
			std::vector<ContactPair> stopped;
			std::vector<ContactPair> started;

			std::set_difference(m_activeContacts.begin(), m_activeContacts.end(), p_touching.begin(), p_touching.end(), std::back_inserter(stopped));
			std::set_difference(p_touching.begin(), p_touching.end(), m_activeContacts.begin(), m_activeContacts.end(), std::back_inserter(started));
			const std::set<ContactPair> newPairs(started.begin(), started.end());
			const std::vector<ContactPair> touching(p_touching.begin(), p_touching.end());

			// Stopped pairs stay registered until dispatched so Forget() can cancel them.
			m_activeContacts.insert(started.begin(), started.end());

			const auto emit = [this](const ContactPair& p_pair, EContactPhase p_phase) {
				if (m_contactHandler && m_activeContacts.contains(p_pair))
				{
					m_contactHandler(p_pair.first, p_pair.second, p_phase);
				}
			};

			for (const auto& pair : stopped)
			{
				emit(pair, EContactPhase::STOP);
				m_activeContacts.erase(pair);
			}

			for (const auto& pair : touching)
			{
				if (newPairs.contains(pair))
				{
					emit(pair, EContactPhase::START);
				}
				emit(pair, EContactPhase::STAY);
			}
		}

	private:
		std::set<ContactPair> m_activeContacts;
		ContactHandler m_contactHandler;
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

	// Bullet is the fallback and is always compiled in.
	std::unique_ptr<IPhysicsWorld> CreateBulletWorld(const PhysicsSettings& p_settings);

#if defined(OVPHYSICS_PHYSX)
	std::unique_ptr<IPhysicsWorld> CreatePhysXWorld(const PhysicsSettings& p_settings);
#endif
}