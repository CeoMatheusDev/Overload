/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#if defined(OVPHYSICS_PHYSX)

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <stdexcept>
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
		using EActivationState = OvPhysics::Entities::PhysicalObject::EActivationState;

		constexpr PxU32 kMaxRaycastHits = 256;
		constexpr float kMinDimension = 0.0001f;

		PxVec3 ToPx(const OvMaths::FVector3& p_vector)
		{
			return PxVec3(p_vector.x, p_vector.y, p_vector.z);
		}

		OvMaths::FVector3 ToOv(const PxVec3& p_vector)
		{
			return OvMaths::FVector3(p_vector.x, p_vector.y, p_vector.z);
		}

		PxTransform ToPx(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation)
		{
			return PxTransform(ToPx(p_position), PxQuat(p_rotation.x, p_rotation.y, p_rotation.z, p_rotation.w).getNormalized());
		}

		float Dimension(float p_value)
		{
			return std::max(std::abs(p_value), kMinDimension);
		}

		/**
		* PhysX allows a single foundation per process, and bodies may outlive their
		* world. The context is shared and released with its last user.
		*/
		class PhysXContext
		{
		public:
			static std::shared_ptr<PhysXContext> Acquire()
			{
				static std::weak_ptr<PhysXContext> instance;
				auto context = instance.lock();
				if (!context)
				{
					context = std::make_shared<PhysXContext>();
					instance = context;
				}
				return context;
			}

			PhysXContext()
			{
				foundation = PxCreateFoundation(PX_PHYSICS_VERSION, m_allocator, m_errorCallback);
				if (!foundation)
				{
					throw std::runtime_error("Failed to create PhysX foundation");
				}

				physics = PxCreatePhysics(PX_PHYSICS_VERSION, *foundation, PxTolerancesScale());
				if (!physics || !PxInitExtensions(*physics, nullptr))
				{
					if (physics) physics->release();
					foundation->release();
					throw std::runtime_error("Failed to create PhysX physics");
				}
			}

			~PhysXContext()
			{
				PxCloseExtensions();
				physics->release();
				foundation->release();
			}

			PhysXContext(const PhysXContext&) = delete;
			PhysXContext& operator=(const PhysXContext&) = delete;

			PxFoundation* foundation = nullptr;
			PxPhysics* physics = nullptr;

		private:
			PxDefaultAllocator m_allocator;
			PxDefaultErrorCallback m_errorCallback;
		};

		PxFilterFlags ContactFilterShader(
			PxFilterObjectAttributes p_attributes0,
			PxFilterData,
			PxFilterObjectAttributes p_attributes1,
			PxFilterData,
			PxPairFlags& p_pairFlags,
			const void*,
			PxU32
		)
		{
			if (PxFilterObjectIsTrigger(p_attributes0) || PxFilterObjectIsTrigger(p_attributes1))
			{
				p_pairFlags = PxPairFlag::eTRIGGER_DEFAULT;
				return PxFilterFlag::eDEFAULT;
			}

			p_pairFlags = PxPairFlag::eCONTACT_DEFAULT
				| PxPairFlag::eDETECT_CCD_CONTACT
				| PxPairFlag::eNOTIFY_TOUCH_FOUND
				| PxPairFlag::eNOTIFY_TOUCH_LOST;
			return PxFilterFlag::eDEFAULT;
		}

		/**
		* Implemented by the world so that a body can drop its contacts when its
		* shape changes (PhysX does not always report them as lost).
		*/
		class IContactOwner
		{
		public:
			virtual void ResetContacts(void* p_userPointer) = 0;
		protected:
			~IContactOwner() = default;
		};

		class PhysXBody final : public IPhysicsBody
		{
		public:
			PhysXBody(
				std::shared_ptr<PhysXContext> p_context,
				const ShapeDesc& p_shape,
				const OvMaths::FVector3& p_position,
				const OvMaths::FQuaternion& p_rotation,
				const BodySettings& p_settings,
				float p_mass,
				bool p_kinematic
			) :
				m_context(std::move(p_context)),
				m_linearFactor(OvMaths::FVector3::One),
				m_angularFactor(OvMaths::FVector3::One)
			{
				PxPhysics& physics = *m_context->physics;
				const PxTransform pose = ToPx(p_position, p_rotation);

				if (p_kinematic || p_mass > 0.0f)
				{
					m_dynamic = physics.createRigidDynamic(pose);
					m_actor = m_dynamic;
					if (m_dynamic && p_kinematic)
					{
						m_dynamic->setRigidBodyFlag(PxRigidBodyFlag::eKINEMATIC, true);
					}
				}
				else
				{
					m_actor = physics.createRigidStatic(pose);
				}

				m_material = physics.createMaterial(p_settings.friction, p_settings.friction, p_settings.restitution);

				if (!m_actor || !m_material)
				{
					throw std::runtime_error("Failed to create PhysX actor");
				}

				// Match Bullet, which multiplies the coefficients of both bodies.
				m_material->setFrictionCombineMode(PxCombineMode::eMULTIPLY);
				m_material->setRestitutionCombineMode(PxCombineMode::eMULTIPLY);

				CreateShape(p_shape);

				if (m_dynamic)
				{
					SetMass(p_mass);
					SetLinearVelocity(p_settings.linearVelocity);
					SetAngularVelocity(p_settings.angularVelocity);
					SetLinearFactor(p_settings.linearFactor);
					SetAngularFactor(p_settings.angularFactor);
				}

				SetTrigger(p_settings.isTrigger);
			}

			~PhysXBody() override
			{
				// Releasing the actor removes it from its scene and releases its shape.
				if (m_actor) m_actor->release();
				if (m_material) m_material->release();
			}

			PxRigidActor& Actor() const { return *m_actor; }

			void ApplyForce(const OvMaths::FVector3& p_force) override
			{
				if (IsSimulated()) m_dynamic->addForce(ToPx(p_force), PxForceMode::eFORCE);
			}

			void ApplyImpulse(const OvMaths::FVector3& p_impulse) override
			{
				if (IsSimulated()) m_dynamic->addForce(ToPx(p_impulse), PxForceMode::eIMPULSE);
			}

			void ClearForces() override
			{
				if (IsSimulated())
				{
					m_dynamic->clearForce(PxForceMode::eFORCE);
					m_dynamic->clearTorque(PxForceMode::eFORCE);
				}
			}

			float GetBounciness() const override { return m_material->getRestitution(); }
			float GetFriction() const override { return m_material->getDynamicFriction(); }

			OvMaths::FVector3 GetLinearVelocity() const override
			{
				return m_dynamic ? ToOv(m_dynamic->getLinearVelocity()) : OvMaths::FVector3::Zero;
			}

			OvMaths::FVector3 GetAngularVelocity() const override
			{
				return m_dynamic ? ToOv(m_dynamic->getAngularVelocity()) : OvMaths::FVector3::Zero;
			}

			OvMaths::FVector3 GetLinearFactor() const override { return m_linearFactor; }
			OvMaths::FVector3 GetAngularFactor() const override { return m_angularFactor; }

			int GetActivationState() const override
			{
				if (m_activationState != EActivationState::ALWAYS_ACTIVE && IsSimulated() && m_dynamic->getScene() && m_dynamic->isSleeping())
				{
					return static_cast<int>(EActivationState::SLEEPING);
				}
				return static_cast<int>(m_activationState);
			}

			void SetActivationState(int p_state) override
			{
				m_activationState = static_cast<EActivationState>(p_state);
				if (!IsSimulated()) return;

				const bool alwaysActive = m_activationState == EActivationState::ALWAYS_ACTIVE;
				m_dynamic->setSleepThreshold(alwaysActive ? 0.0f : 5e-5f * m_context->physics->getTolerancesScale().speed * m_context->physics->getTolerancesScale().speed);
				ApplyActivationState();
			}

			// Waking or sleeping an actor is only valid once it is in a scene.
			void ApplyActivationState()
			{
				if (!IsSimulated() || !m_dynamic->getScene()) return;

				if (m_activationState == EActivationState::SLEEPING || m_activationState == EActivationState::ALWAYS_SLEEPING)
				{
					m_dynamic->putToSleep();
				}
				else
				{
					m_dynamic->wakeUp();
				}
			}

			void SetBounciness(float p_bounciness) override
			{
				m_material->setRestitution(std::clamp(p_bounciness, 0.0f, 1.0f));
			}

			void SetFriction(float p_friction) override
			{
				m_material->setStaticFriction(std::max(p_friction, 0.0f));
				m_material->setDynamicFriction(std::max(p_friction, 0.0f));
			}

			void SetLinearVelocity(const OvMaths::FVector3& p_velocity) override
			{
				if (IsSimulated()) m_dynamic->setLinearVelocity(ToPx(p_velocity));
			}

			void SetAngularVelocity(const OvMaths::FVector3& p_velocity) override
			{
				if (IsSimulated()) m_dynamic->setAngularVelocity(ToPx(p_velocity));
			}

			// PhysX only locks axes: a factor of 0 locks, any other value leaves it free.
			void SetLinearFactor(const OvMaths::FVector3& p_factor) override
			{
				m_linearFactor = p_factor;
				if (!m_dynamic) return;
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_X, p_factor.x == 0.0f);
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Y, p_factor.y == 0.0f);
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_LINEAR_Z, p_factor.z == 0.0f);
			}

			void SetAngularFactor(const OvMaths::FVector3& p_factor) override
			{
				m_angularFactor = p_factor;
				if (!m_dynamic) return;
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_X, p_factor.x == 0.0f);
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Y, p_factor.y == 0.0f);
				m_dynamic->setRigidDynamicLockFlag(PxRigidDynamicLockFlag::eLOCK_ANGULAR_Z, p_factor.z == 0.0f);
			}

			void SetMass(float p_mass) override
			{
				if (m_dynamic && p_mass > 0.0f)
				{
					// Trigger shapes are not simulation shapes but still define the inertia.
					PxRigidBodyExt::setMassAndUpdateInertia(*m_dynamic, p_mass, nullptr, true);
				}
			}

			void SetTrigger(bool p_trigger) override
			{
				const bool isTrigger = m_shape->getFlags() & PxShapeFlag::eTRIGGER_SHAPE;
				if (p_trigger == isTrigger) return;

				// A shape can never be both: always clear one flag before setting the other.
				if (p_trigger)
				{
					m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, false);
					m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, true);
				}
				else
				{
					m_shape->setFlag(PxShapeFlag::eTRIGGER_SHAPE, false);
					m_shape->setFlag(PxShapeFlag::eSIMULATION_SHAPE, true);
				}

				if (PxScene* scene = m_actor->getScene())
				{
					static_cast<IContactOwner*>(scene->userData)->ResetContacts(m_actor->userData);
					scene->resetFiltering(*m_actor);
				}
			}

			void SetCollisionDetectionMode(bool p_continuous) override
			{
				// PhysX does not support swept CCD on kinematic bodies.
				if (IsSimulated()) m_dynamic->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, p_continuous);
			}

			void SetTransform(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation) override
			{
				const PxTransform pose = ToPx(p_position, p_rotation);

				if (m_dynamic && !IsSimulated() && m_dynamic->getScene())
				{
					m_dynamic->setKinematicTarget(pose);
				}
				else
				{
					m_actor->setGlobalPose(pose);
				}
			}

			void GetTransform(OvMaths::FVector3& p_position, OvMaths::FQuaternion& p_rotation) const override
			{
				const PxTransform pose = m_actor->getGlobalPose();
				p_position = ToOv(pose.p);
				p_rotation = OvMaths::FQuaternion(pose.q.x, pose.q.y, pose.q.z, pose.q.w);
			}

			void SetUserPointer(void* p_userPointer) override { m_actor->userData = p_userPointer; }
			void* GetUserPointer() const override { return m_actor->userData; }

		private:
			// Dynamic and not kinematic: forces and velocities are only valid on those.
			bool IsSimulated() const
			{
				return m_dynamic && !(m_dynamic->getRigidBodyFlags() & PxRigidBodyFlag::eKINEMATIC);
			}

			void CreateShape(const ShapeDesc& p_shape)
			{
				PxPhysics& physics = *m_context->physics;
				const auto& scale = p_shape.scaling;
				PxTransform localPose(PxIdentity);

				switch (p_shape.type)
				{
				case ShapeDesc::EType::BOX:
					m_shape = physics.createShape(PxBoxGeometry(
						Dimension(p_shape.halfExtents.x * scale.x),
						Dimension(p_shape.halfExtents.y * scale.y),
						Dimension(p_shape.halfExtents.z * scale.z)
					), *m_material, true);
					break;
				case ShapeDesc::EType::SPHERE:
					m_shape = physics.createShape(PxSphereGeometry(
						Dimension(p_shape.radius * std::max({ scale.x, scale.y, scale.z }))
					), *m_material, true);
					break;
				case ShapeDesc::EType::CAPSULE:
					// PhysicalCapsule stores the radial scale in x and the height scale in y.
					m_shape = physics.createShape(PxCapsuleGeometry(
						Dimension(p_shape.radius * scale.x),
						Dimension(p_shape.height * 0.5f * scale.y)
					), *m_material, true);
					// PhysX capsules lie along X, the engine expects them along Y.
					localPose.q = PxQuat(PxHalfPi, PxVec3(0.0f, 0.0f, 1.0f));
					break;
				}

				if (!m_shape)
				{
					throw std::runtime_error("Failed to create PhysX shape");
				}

				m_shape->setLocalPose(localPose);
				m_actor->attachShape(*m_shape);
				m_shape->release(); // The actor now holds the only reference.
			}

			// Declared first so that it is destroyed last.
			std::shared_ptr<PhysXContext> m_context;
			PxRigidActor* m_actor = nullptr;
			PxRigidDynamic* m_dynamic = nullptr;
			PxShape* m_shape = nullptr;
			PxMaterial* m_material = nullptr;
			OvMaths::FVector3 m_linearFactor;
			OvMaths::FVector3 m_angularFactor;
			EActivationState m_activationState = EActivationState::ACTIVE;
		};

		class PhysXWorld final : public IPhysicsWorld, public PxSimulationEventCallback, public IContactOwner
		{
		public:
			explicit PhysXWorld(const PhysicsSettings& p_settings) : m_context(PhysXContext::Acquire())
			{
				const uint32_t threads = std::thread::hardware_concurrency();
				m_dispatcher = PxDefaultCpuDispatcherCreate(threads > 1 ? threads - 1 : 1);

				PxSceneDesc sceneDesc(m_context->physics->getTolerancesScale());
				sceneDesc.gravity = ToPx(p_settings.gravity);
				sceneDesc.cpuDispatcher = m_dispatcher;
				sceneDesc.filterShader = ContactFilterShader;
				sceneDesc.simulationEventCallback = this;
				sceneDesc.flags |= PxSceneFlag::eENABLE_CCD;
				sceneDesc.userData = static_cast<IContactOwner*>(this);

				m_scene = m_dispatcher ? m_context->physics->createScene(sceneDesc) : nullptr;

				if (!m_scene)
				{
					if (m_dispatcher) m_dispatcher->release();
					throw std::runtime_error("Failed to create PhysX scene");
				}
			}

			~PhysXWorld() override
			{
				m_scene->release();
				m_dispatcher->release();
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
				m_scene->simulate(p_deltaTime);
				m_scene->fetchResults(true); // Runs onContact and onTrigger.
				DispatchContacts(m_touching);
			}

			std::unique_ptr<IPhysicsBody> CreateBody(
				const ShapeDesc& p_shape,
				const OvMaths::FVector3& p_position,
				const OvMaths::FQuaternion& p_rotation,
				const BodySettings& p_settings,
				float p_mass,
				bool p_kinematic
			) override
			{
				return std::make_unique<PhysXBody>(m_context, p_shape, p_position, p_rotation, p_settings, p_mass, p_kinematic);
			}

			void AddBody(IPhysicsBody& p_body) override
			{
				auto& body = static_cast<PhysXBody&>(p_body);
				if (!body.Actor().getScene())
				{
					m_scene->addActor(body.Actor());
					body.ApplyActivationState();
				}
			}

			void RemoveBody(IPhysicsBody& p_body) override
			{
				auto& body = static_cast<PhysXBody&>(p_body);
				if (body.Actor().getScene() == m_scene)
				{
					// The next dispatch reports STOP unless the pair is found again.
					ResetContacts(body.Actor().userData);
					m_scene->removeActor(body.Actor());
				}
			}

			void Forget(void* p_userPointer) override
			{
				IPhysicsWorld::Forget(p_userPointer);
				ResetContacts(p_userPointer);
			}

			void ResetContacts(void* p_userPointer) override
			{
				EraseContacts(m_touching, p_userPointer);
			}

			RaycastResult Raycast(
				const OvMaths::FVector3& p_origin,
				const OvMaths::FVector3& p_direction,
				float p_distance
			) override
			{
				RaycastResult result;

				const PxVec3 direction = ToPx(p_direction);
				const float length = direction.magnitude();
				const float distance = p_distance * length; // Same reach as the Bullet backend.

				if (length <= 0.0f || distance <= 0.0f)
				{
					return result;
				}

				const PxVec3 origin = ToPx(p_origin);
				const PxVec3 unit = direction / length;

				PxRaycastBuffer closest;
				if (!m_scene->raycast(origin, unit, distance, closest) || !closest.hasBlock)
				{
					return result;
				}

				result.first = closest.block.actor->userData;

				std::vector<PxRaycastHit> touches(kMaxRaycastHits);
				PxRaycastBuffer all(touches.data(), kMaxRaycastHits);
				const PxQueryFilterData filter(PxQueryFlag::eSTATIC | PxQueryFlag::eDYNAMIC | PxQueryFlag::eNO_BLOCK);
				m_scene->raycast(origin, unit, distance, all, PxHitFlag::eDEFAULT, filter);

				for (PxU32 i = 0; i < all.nbTouches; ++i)
				{
					result.objects.push_back(all.touches[i].actor->userData);
				}

				return result;
			}

			void onContact(const PxContactPairHeader& p_header, const PxContactPair* p_pairs, PxU32 p_count) override
			{
				if (p_header.flags & (PxContactPairHeaderFlag::eREMOVED_ACTOR_0 | PxContactPairHeaderFlag::eREMOVED_ACTOR_1))
				{
					return;
				}

				for (PxU32 i = 0; i < p_count; ++i)
				{
					UpdatePair(
						p_header.actors[0],
						p_header.actors[1],
						p_pairs[i].events & PxPairFlag::eNOTIFY_TOUCH_FOUND,
						p_pairs[i].events & PxPairFlag::eNOTIFY_TOUCH_LOST
					);
				}
			}

			void onTrigger(PxTriggerPair* p_pairs, PxU32 p_count) override
			{
				for (PxU32 i = 0; i < p_count; ++i)
				{
					if (p_pairs[i].flags & (PxTriggerPairFlag::eREMOVED_SHAPE_TRIGGER | PxTriggerPairFlag::eREMOVED_SHAPE_OTHER))
					{
						continue;
					}

					UpdatePair(
						p_pairs[i].triggerActor,
						p_pairs[i].otherActor,
						p_pairs[i].status == PxPairFlag::eNOTIFY_TOUCH_FOUND,
						p_pairs[i].status == PxPairFlag::eNOTIFY_TOUCH_LOST
					);
				}
			}

			void onConstraintBreak(PxConstraintInfo*, PxU32) override {}
			void onWake(PxActor**, PxU32) override {}
			void onSleep(PxActor**, PxU32) override {}
			void onAdvance(const PxRigidBody* const*, const PxTransform*, const PxU32) override {}

		private:
			// PhysX reports transitions only, so the touching pairs are kept between steps.
			void UpdatePair(const PxActor* p_first, const PxActor* p_second, bool p_found, bool p_lost)
			{
				if (!p_first || !p_second || !p_first->userData || !p_second->userData) return;

				const auto pair = MakeContactPair(p_first->userData, p_second->userData);
				if (p_found) m_touching.insert(pair);
				else if (p_lost) m_touching.erase(pair);
			}

			std::shared_ptr<PhysXContext> m_context;
			PxDefaultCpuDispatcher* m_dispatcher = nullptr;
			PxScene* m_scene = nullptr;
			std::set<ContactPair> m_touching;
		};
	}

	std::unique_ptr<IPhysicsWorld> CreatePhysXWorld(const PhysicsSettings& p_settings)
	{
		return std::make_unique<PhysXWorld>(p_settings);
	}
}

#endif
