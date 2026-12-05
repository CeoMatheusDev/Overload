/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <thread>
#include <vector>

#include <PxPhysicsAPI.h>

#include <OvPhysics/Backend/PhysicsBackend.h>
#include <OvPhysics/Entities/PhysicalObject.h>

using namespace physx;

namespace OvPhysics::Backend
{
	namespace
	{
		PxQuat ToPx(const OvMaths::FQuaternion& p_quaternion)
		{
			return PxQuat(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
		}

		OvMaths::FQuaternion ToOv(const PxQuat& p_quaternion)
		{
			return OvMaths::FQuaternion(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
		}

		PxVec3 ToPx(const OvMaths::FVector3& p_vector)
		{
			return PxVec3(p_vector.x, p_vector.y, p_vector.z);
		}

		OvMaths::FVector3 ToOv(const PxVec3& p_vector)
		{
			return OvMaths::FVector3(p_vector.x, p_vector.y, p_vector.z);
		}

		int PhysXActivationStateToInternal(OvPhysics::Entities::PhysicalObject::EActivationState p_state)
		{
			return static_cast<int>(p_state) - 1;
		}

		OvPhysics::Entities::PhysicalObject::EActivationState InternalToPhysXActivationState(int p_state)
		{
			return static_cast<OvPhysics::Entities::PhysicalObject::EActivationState>(p_state + 1);
		}

		// Custom filter shader that enables contact notifications for all dynamic-static pairs
		// and touch notifications for pairs involving at least one trigger shape.
		PxFilterFlags ContactFilterShader(
			PxFilterObjectAttributes p_attributes0,
			PxFilterData p_filterData0,
			PxFilterObjectAttributes p_attributes1,
			PxFilterData p_filterData1,
			PxPairFlags& p_pairFlags,
			const void*,
			PxU32
		)
		{
			if (PxFilterObjectIsTrigger(p_attributes0) || PxFilterObjectIsTrigger(p_attributes1))
			{
				p_pairFlags = PxPairFlag::eTRIGGER_DEFAULT | PxPairFlag::eNOTIFY_TOUCH_FOUND | PxPairFlag::eNOTIFY_TOUCH_LOST;
				return PxFilterFlags();
			}

			if (PxFilterObjectIsKinematic(p_attributes0) && PxFilterObjectIsKinematic(p_attributes1))
			{
				return PxFilterFlag::eSUPPRESS;
			}

			p_pairFlags = PxPairFlag::eCONTACT_DEFAULT | PxPairFlag::eNOTIFY_TOUCH_FOUND | PxPairFlag::eNOTIFY_TOUCH_LOST;
			return PxFilterFlags();
		}

		PxGeometry* MakeGeometry(const ShapeDesc& p_shape)
		{
			switch (p_shape.type)
			{
			case ShapeDesc::EType::BOX:
				return new PxBoxGeometry(
					std::abs(p_shape.halfExtents.x) * std::abs(p_shape.scaling.x),
					std::abs(p_shape.halfExtents.y) * std::abs(p_shape.scaling.y),
					std::abs(p_shape.halfExtents.z) * std::abs(p_shape.scaling.z)
				);
			case ShapeDesc::EType::SPHERE:
				return new PxSphereGeometry(std::abs(p_shape.radius) * std::max({ p_shape.scaling.x, p_shape.scaling.y, p_shape.scaling.z }));
			case ShapeDesc::EType::CAPSULE:
			{
				const float radius = std::abs(p_shape.radius) * std::max({ p_shape.scaling.x, p_shape.scaling.z });
				const float halfHeight = std::abs(p_shape.height) * 0.5f * std::abs(p_shape.scaling.y);
				return new PxCapsuleGeometry(radius, halfHeight);
			}
			}
			return nullptr;
		}
	}

	class PhysXBody final : public IPhysicsBody
	{
	public:
		PhysXBody(
			PxPhysics* p_physics,
			const ShapeDesc& p_shape,
			const OvMaths::FVector3& p_position,
			const OvMaths::FQuaternion& p_rotation,
			const Settings::BodySettings& p_settings,
			float p_mass,
			bool p_kinematic,
			PxMaterial* p_material
		) : m_physics(p_physics), m_material(p_material)
		{
			const PxTransform pose(ToPx(p_position), ToPx(p_rotation));
			const bool isKinematic = p_kinematic;
			const bool isDynamic = p_mass > 0.0f && !p_kinematic;

			if (isKinematic)
			{
				m_actor = p_physics->createRigidDynamic(pose);
				static_cast<PxRigidDynamic*>(m_actor)->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
			}
			else if (isDynamic)
			{
				m_actor = p_physics->createRigidDynamic(pose);
			}
			else
			{
				m_actor = p_physics->createRigidStatic(pose);
			}

			m_shape = p_physics->createShape(*MakeGeometry(p_shape), *p_material);
			m_actor->attachShape(*m_shape);

			// Configure trigger shape flags
			if (p_settings.isTrigger)
			{
				m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
				m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
			}
			else
			{
				m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, false);
				m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);
				m_shape->setFlag(PxShapeFlag::eSCENE_QUERY_SHAPE, true);
			}

			if (isDynamic)
			{
				PxRigidBodyExt::setMassAndUpdateInertia(*static_cast<PxRigidDynamic*>(m_actor), p_mass);
			}

			if (isDynamic)
			{
				static_cast<PxRigidDynamic*>(m_actor)->setLinearVelocity(ToPx(p_settings.linearVelocity));
				static_cast<PxRigidDynamic*>(m_actor)->setAngularVelocity(ToPx(p_settings.angularVelocity));
			}
			if (p_settings.isTrigger)
			{
				m_material->setRestitution(0.0f);
				m_material->setStaticFriction(0.0f);
				m_material->setDynamicFriction(0.0f);
			}
			else
			{
				m_material->setRestitution(p_settings.restitution);
				m_material->setStaticFriction(p_settings.friction);
				m_material->setDynamicFriction(p_settings.friction);
			}
		}

		~PhysXBody() override
		{
			if (m_shape)
			{
				m_shape->release();
				m_shape = nullptr;
			}
			if (m_actor)
			{
				m_actor->release();
				m_actor = nullptr;
			}
			if (m_material)
			{
				m_material->release();
				m_material = nullptr;
			}
		}

		void ApplyForce(const OvMaths::FVector3& p_force) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				dynamic->addForce(ToPx(p_force));
			}
		}

		void ApplyImpulse(const OvMaths::FVector3& p_impulse) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				dynamic->addForce(ToPx(p_impulse), PxForceMode::eIMPULSE);
			}
		}

		void ClearForces() override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				dynamic->clearForce(PxForceMode::eFORCE);
				dynamic->clearTorque(PxForceMode::eFORCE);
			}
		}

		float GetBounciness() const override
		{
			return m_material ? m_material->getRestitution() : 0.0f;
		}

		float GetFriction() const override
		{
			if (!m_material) return 0.0f;
			return std::max(m_material->getStaticFriction(), m_material->getDynamicFriction());
		}

		OvMaths::FVector3 GetLinearVelocity() const override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				return ToOv(dynamic->getLinearVelocity());
			}
			return OvMaths::FVector3::Zero;
		}

		OvMaths::FVector3 GetAngularVelocity() const override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				return ToOv(dynamic->getAngularVelocity());
			}
			return OvMaths::FVector3::Zero;
		}

		OvMaths::FVector3 GetLinearFactor() const override
		{
			// Linear factor not directly supported in PhysX 5
			return OvMaths::FVector3::One;
		}

		OvMaths::FVector3 GetAngularFactor() const override
		{
			// Angular factor not directly supported in PhysX 5
			return OvMaths::FVector3::One;
		}

		int GetActivationState() const override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				return dynamic->isSleeping() ? PhysXActivationStateToInternal(OvPhysics::Entities::PhysicalObject::EActivationState::SLEEPING)
					: PhysXActivationStateToInternal(OvPhysics::Entities::PhysicalObject::EActivationState::ACTIVE);
			}
			return PhysXActivationStateToInternal(OvPhysics::Entities::PhysicalObject::EActivationState::ALWAYS_ACTIVE);
		}

		void SetActivationState(int p_state) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				OvPhysics::Entities::PhysicalObject::EActivationState state = InternalToPhysXActivationState(p_state);
				switch (state)
				{
				case OvPhysics::Entities::PhysicalObject::EActivationState::ACTIVE:
				case OvPhysics::Entities::PhysicalObject::EActivationState::ALWAYS_ACTIVE:
					dynamic->wakeUp();
					dynamic->setSleepThreshold(0.0f);
					break;
				case OvPhysics::Entities::PhysicalObject::EActivationState::SLEEPING:
				case OvPhysics::Entities::PhysicalObject::EActivationState::ALWAYS_SLEEPING:
					dynamic->putToSleep();
					break;
				case OvPhysics::Entities::PhysicalObject::EActivationState::LOOKING_FOR_SLEEP:
					dynamic->putToSleep();
					break;
				}
			}
		}

		void SetBounciness(float p_bounciness) override
		{
			if (m_material)
			{
				m_material->setRestitution(p_bounciness);
			}
		}

		void SetFriction(float p_friction) override
		{
			if (m_material)
			{
				m_material->setStaticFriction(p_friction);
				m_material->setDynamicFriction(p_friction);
			}
		}

		void SetLinearVelocity(const OvMaths::FVector3& p_velocity) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				dynamic->setLinearVelocity(ToPx(p_velocity));
			}
		}

		void SetAngularVelocity(const OvMaths::FVector3& p_velocity) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				dynamic->setAngularVelocity(ToPx(p_velocity));
			}
		}

		void SetLinearFactor(const OvMaths::FVector3& /*p_factor*/) override
		{
			// Linear factor not directly supported in PhysX 5
		}

		void SetAngularFactor(const OvMaths::FVector3& /*p_factor*/) override
		{
			// Angular factor not directly supported in PhysX 5
		}

		void SetMass(float p_mass) override
		{
			if (auto* dynamic = static_cast<PxRigidDynamic*>(m_actor))
			{
				PxRigidBodyExt::setMassAndUpdateInertia(*dynamic, p_mass);
			}
		}

		void SetTrigger(bool p_trigger) override
		{
			if (p_trigger)
			{
				m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
				m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
			}
			else
			{
				m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, false);
				m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);
				m_shape->setFlag(PxShapeFlag::eSCENE_QUERY_SHAPE, true);
			}
		}

		void SetCollisionDetectionMode(bool /*p_continuous*/) override
		{
			// CCD not directly supported in PhysX 5 in the same way as earlier versions
		}

		void SetTransform(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation) override
		{
			const PxTransform pose(ToPx(p_position), ToPx(p_rotation));
			if (m_actor->getType() == PxActorType::eRIGID_DYNAMIC)
			{
				auto* dynamic = static_cast<PxRigidDynamic*>(m_actor);
				if (dynamic->getRigidBodyFlags() & PxRigidBodyFlag::eKINEMATIC)
				{
					dynamic->setKinematicTarget(pose);
					return;
				}
			}
			m_actor->setGlobalPose(pose, true);
		}

		void GetTransform(OvMaths::FVector3& p_position, OvMaths::FQuaternion& p_rotation) const override
		{
			const PxTransform pose = m_actor->getGlobalPose();
			p_position = ToOv(pose.p);
			p_rotation = ToOv(pose.q);
		}

		void SetUserPointer(void* p_userPointer) override
		{
			m_actor->userData = p_userPointer;
		}

		void* GetUserPointer() const override
		{
			return m_actor->userData;
		}

		PxRigidActor* GetActor() const
		{
			return m_actor;
		}

	private:
		PxPhysics* m_physics = nullptr;
		PxRigidActor* m_actor = nullptr;
		PxShape* m_shape = nullptr;
		PxMaterial* m_material = nullptr;
	};

	class PhysXWorld final : public IPhysicsWorld, public PxSimulationEventCallback
	{
	public:
		explicit PhysXWorld(const Settings::PhysicsSettings& p_settings)
		{
			m_allocator = &m_defaultAllocator;
			m_errorCallback = &m_defaultErrorCallback;

			m_foundation = PxCreateFoundation(PX_PHYSICS_VERSION, *m_allocator, *m_errorCallback);
			if (!m_foundation)
			{
				throw std::runtime_error("Failed to create PhysX foundation");
			}

			PxTolerancesScale scale;
			scale.length = 1.0f;
			scale.speed = 10.0f;

			m_physics = PxCreatePhysics(PX_PHYSICS_VERSION, *m_foundation, scale, false, nullptr);
			if (!m_physics)
			{
				throw std::runtime_error("Failed to create PhysX physics");
			}

			PxInitExtensions(*m_physics, nullptr);

			PxSceneDesc sceneDesc(scale);
			sceneDesc.gravity = ToPx(p_settings.gravity);
			sceneDesc.cpuDispatcher = PxDefaultCpuDispatcherCreate(std::max(1u, std::thread::hardware_concurrency()));
			sceneDesc.filterShader = ContactFilterShader;
			sceneDesc.simulationEventCallback = this;

			m_scene = m_physics->createScene(sceneDesc);
		}

		~PhysXWorld() override
		{
			if (m_scene)
			{
				m_scene->release();
				m_scene = nullptr;
			}
			if (m_physics)
			{
				PxCloseExtensions();
				m_physics->release();
				m_physics = nullptr;
			}
			if (m_foundation)
			{
				m_foundation->release();
				m_foundation = nullptr;
			}
		}

		void SetGravity(const OvMaths::FVector3& p_gravity) override
		{
			m_scene->setGravity(ToPx(p_gravity));
		}

		OvMaths::FVector3 GetGravity() const override
		{
			return ToOv(m_scene->getGravity());
		}

		void Step(float p_deltaTime) override
		{
			for (auto& pair : m_pairs)
			{
				pair.second.seen = false;
			}

			m_scene->simulate(p_deltaTime);
			m_scene->fetchResults(true);

			if (m_contactHandler)
			{
				for (auto iterator = m_pairs.begin(); iterator != m_pairs.end();)
				{
					PairState& state = iterator->second;
					if (!state.seen)
					{
						m_contactHandler(iterator->first.first, iterator->first.second, EContactPhase::STOP);
						iterator = m_pairs.erase(iterator);
						continue;
					}

					if (state.started)
					{
						m_contactHandler(iterator->first.first, iterator->first.second, EContactPhase::START);
						state.started = false;
					}
					m_contactHandler(iterator->first.first, iterator->first.second, EContactPhase::STAY);
					++iterator;
				}
			}
		}

		std::unique_ptr<IPhysicsBody> CreateBody(
			const ShapeDesc& p_shape,
			const OvMaths::FVector3& p_position,
			const OvMaths::FQuaternion& p_rotation,
			const Settings::BodySettings& p_settings,
			float p_mass,
			bool p_kinematic
		) override
		{
			PxMaterial* material = m_physics->createMaterial(p_settings.friction, p_settings.friction, p_settings.restitution);
			return std::make_unique<PhysXBody>(m_physics, p_shape, p_position, p_rotation, p_settings, p_mass, p_kinematic, material);
		}

		void AddBody(IPhysicsBody& p_body) override
		{
			auto& body = static_cast<PhysXBody&>(p_body);
			if (!m_addedBodies.count(&body))
			{
				m_scene->addActor(*body.GetActor());
				m_addedBodies.insert(&body);
			}
		}

		void RemoveBody(IPhysicsBody& p_body) override
		{
			auto& body = static_cast<PhysXBody&>(p_body);
			if (m_addedBodies.erase(&body))
			{
				body.GetActor()->release();
			}
		}

		RaycastResult Raycast(
			const OvMaths::FVector3& p_origin,
			const OvMaths::FVector3& p_direction,
			float p_distance
		) override
		{
			RaycastResult result;

			if (p_direction == OvMaths::FVector3::Zero)
			{
				return result;
			}

			const PxVec3 origin = ToPx(p_origin);
			const PxVec3 normalizedDir = ToPx(p_direction).getNormalized();

			struct AllHitsCallback : PxRaycastCallback
			{
				std::vector<void*>& outObjects;
				AllHitsCallback(std::vector<void*>& objects) : PxRaycastCallback(nullptr, 0), outObjects(objects) {}

				PxAgain processTouches(const PxRaycastHit*, PxU32) override
				{
					return true;
				}
			} allCallback(result.objects);

			m_scene->raycast(origin, normalizedDir, p_distance, allCallback);

			struct ClosestCallback : PxRaycastCallback
			{
				void* first = nullptr;
				PxRaycastHit hit;
				ClosestCallback() : PxRaycastCallback(nullptr, 0) {}

				bool hasHit() const { return hit.distance < PX_MAX_REAL; }

				PxAgain processTouches(const PxRaycastHit*, PxU32) override { return true; }
			} closestCallback;

			m_scene->raycast(origin, normalizedDir, p_distance, closestCallback);

			if (closestCallback.hasHit())
			{
				result.first = closestCallback.hit.actor->userData;
			}

			return result;
		}

		void SetContactHandler(ContactHandler p_handler) override
		{
			m_contactHandler = std::move(p_handler);
		}

		// PxSimulationEventCallback implementation
		void onContact(const PxContactPairHeader& p_header, const PxContactPair* p_pairs, PxU32 p_count) override
		{
			HandleContacts(p_header, p_pairs, p_count);
		}

		void onConstraintBreak(PxConstraintInfo*, PxU32) override {}
		void onWake(PxActor**, PxU32) override {}
		void onSleep(PxActor**, PxU32) override {}
		void onTrigger(PxTriggerPair*, PxU32) override {}
		void onAdvance(const PxRigidBody*const* bodyBuffer, const PxTransform* poseBuffer, const PxU32 count) override {}

	private:
		struct PairState
		{
			bool seen = false;
			bool started = false;
		};

		void HandleContacts(
			const PxContactPairHeader& p_header,
			const PxContactPair* p_pairs,
			PxU32 p_count
		)
		{
			for (PxU32 i = 0; i < p_count; ++i)
			{
				const PxContactPair& pair = p_pairs[i];
				// In PhysX 5, check for lost touch event to skip removed contacts
				if (pair.events & PxPairFlag::eNOTIFY_TOUCH_LOST)
				{
					continue;
				}

				/* Check if either actor was removed from scene using header flags */
				PxContactPairHeaderFlags headerFlags = p_header.flags;
				if (headerFlags & PxContactPairHeaderFlag::eREMOVED_ACTOR_0 || 
					headerFlags & PxContactPairHeaderFlag::eREMOVED_ACTOR_1)
				{
					continue;
				}

				if (!p_header.actors[0] || !p_header.actors[1])
				{
					continue;
				}

				void* ptr0 = p_header.actors[0]->userData;
				void* ptr1 = p_header.actors[1]->userData;

				if (!ptr0 || !ptr1)
				{
					continue;
				}

				auto key = MakeKey(ptr0, ptr1);
				auto [iterator, inserted] = m_pairs.try_emplace(key);
				if (inserted)
				{
					iterator->second.started = true;
				}
				iterator->second.seen = true;
			}
		}

		static std::pair<void*, void*> MakeKey(void* p_a, void* p_b)
		{
			if (std::less<void*>()(p_b, p_a))
			{
				std::swap(p_a, p_b);
			}
			return { p_a, p_b };
		}

		PxDefaultAllocator m_defaultAllocator;
		PxDefaultErrorCallback m_defaultErrorCallback;
		PxAllocatorCallback* m_allocator = nullptr;
		PxErrorCallback* m_errorCallback = nullptr;
		PxFoundation* m_foundation = nullptr;
		PxPhysics* m_physics = nullptr;
		PxScene* m_scene = nullptr;
		std::set<const PhysXBody*> m_addedBodies;
		std::map<std::pair<void*, void*>, PairState> m_pairs;
		ContactHandler m_contactHandler;
	};

	std::unique_ptr<IPhysicsWorld> CreatePhysXWorld(const PhysicsSettings& p_settings)
	{
		return std::make_unique<PhysXWorld>(p_settings);
	}
}
