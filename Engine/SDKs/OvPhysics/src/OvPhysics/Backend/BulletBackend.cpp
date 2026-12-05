/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <limits>
#include <map>
#include <memory>
#include <vector>

#include <bullet/btBulletCollisionCommon.h>
#include <bullet/btBulletDynamicsCommon.h>

#include <OvPhysics/Backend/PhysicsBackend.h>

namespace OvPhysics::Backend
{
	namespace
	{
		btVector3 ToBt(const OvMaths::FVector3& p_vector)
		{
			return btVector3(p_vector.x, p_vector.y, p_vector.z);
		}

		OvMaths::FVector3 ToOv(const btVector3& p_vector)
		{
			return OvMaths::FVector3(p_vector.getX(), p_vector.getY(), p_vector.getZ());
		}

		btQuaternion ToBt(const OvMaths::FQuaternion& p_quaternion)
		{
			return btQuaternion(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
		}

		OvMaths::FQuaternion ToOv(const btQuaternion& p_quaternion)
		{
			return OvMaths::FQuaternion(p_quaternion.getX(), p_quaternion.getY(), p_quaternion.getZ(), p_quaternion.getW());
		}

		btTransform ToBt(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation)
		{
			return btTransform(ToBt(p_rotation), ToBt(p_position));
		}

		void AddFlag(btCollisionObject& p_object, btCollisionObject::CollisionFlags p_flag)
		{
			p_object.setCollisionFlags(p_object.getCollisionFlags() | p_flag);
		}

		void RemoveFlag(btCollisionObject& p_object, btCollisionObject::CollisionFlags p_flag)
		{
			p_object.setCollisionFlags(p_object.getCollisionFlags() & ~p_flag);
		}

		std::unique_ptr<btCollisionShape> MakeShape(const ShapeDesc& p_shape)
		{
			switch (p_shape.type)
			{
			case ShapeDesc::EType::BOX:
			{
				auto shape = std::make_unique<btBoxShape>(ToBt(p_shape.halfExtents));
				shape->setLocalScaling(ToBt(p_shape.scaling));
				return shape;
			}
			case ShapeDesc::EType::SPHERE:
			{
				auto shape = std::make_unique<btSphereShape>(p_shape.radius);
				const float scale = std::max({ p_shape.scaling.x, p_shape.scaling.y, p_shape.scaling.z });
				shape->setLocalScaling(btVector3(scale, scale, scale));
				return shape;
			}
			case ShapeDesc::EType::CAPSULE:
			{
				auto shape = std::make_unique<btCapsuleShape>(p_shape.radius, p_shape.height);
				shape->setLocalScaling(btVector3(std::max(p_shape.scaling.x, p_shape.scaling.z), p_shape.scaling.y, 1.0f));
				return shape;
			}
			}

			return nullptr;
		}

		class BulletBody final : public IPhysicsBody
		{
		public:
			BulletBody(
				std::unique_ptr<btCollisionShape> p_shape,
				const OvMaths::FVector3& p_position,
				const OvMaths::FQuaternion& p_rotation,
				const Settings::BodySettings& p_settings,
				float p_mass
			) :
				m_shape(std::move(p_shape))
			{
				m_inertialMass = p_mass;
				m_motion = std::make_unique<btDefaultMotionState>(ToBt(p_position, p_rotation));

				btVector3 inertia(0.0f, 0.0f, 0.0f);
				if (p_mass > 0.0f)
				{
					m_shape->calculateLocalInertia(p_mass, inertia);
				}

				m_body = std::make_unique<btRigidBody>(
					btRigidBody::btRigidBodyConstructionInfo{ p_mass, m_motion.get(), m_shape.get(), inertia }
				);

				m_body->setRestitution(p_settings.restitution);
				m_body->setFriction(p_settings.friction);
				m_body->setLinearVelocity(ToBt(p_settings.linearVelocity));
				m_body->setAngularVelocity(ToBt(p_settings.angularVelocity));
				m_body->setLinearFactor(ToBt(p_settings.linearFactor));
				m_body->setAngularFactor(ToBt(p_settings.angularFactor));
				SetTrigger(p_settings.isTrigger);
				SetCollisionDetectionMode(false);
			}

			btRigidBody& Native()
			{
				return *m_body;
			}

			bool IsAdded() const
			{
				return m_added;
			}

			void MarkAdded(bool p_added)
			{
				m_added = p_added;
			}

			void ApplyForce(const OvMaths::FVector3& p_force) override
			{
				m_body->applyCentralForce(ToBt(p_force));
			}

			void ApplyImpulse(const OvMaths::FVector3& p_impulse) override
			{
				m_body->applyCentralImpulse(ToBt(p_impulse));
			}

			void ClearForces() override
			{
				m_body->clearForces();
			}

			float GetBounciness() const override
			{
				return m_body->getRestitution();
			}

			float GetFriction() const override
			{
				return m_body->getFriction();
			}

			OvMaths::FVector3 GetLinearVelocity() const override
			{
				return ToOv(m_body->getLinearVelocity());
			}

			OvMaths::FVector3 GetAngularVelocity() const override
			{
				return ToOv(m_body->getAngularVelocity());
			}

			OvMaths::FVector3 GetLinearFactor() const override
			{
				return ToOv(m_body->getLinearFactor());
			}

			OvMaths::FVector3 GetAngularFactor() const override
			{
				return ToOv(m_body->getAngularFactor());
			}

			int GetActivationState() const override
			{
				return m_body->getActivationState();
			}

			void SetActivationState(int p_state) override
			{
				m_body->setActivationState(p_state);
			}

			void SetBounciness(float p_bounciness) override
			{
				m_body->setRestitution(p_bounciness);
			}

			void SetFriction(float p_friction) override
			{
				m_body->setFriction(p_friction);
			}

			void SetLinearVelocity(const OvMaths::FVector3& p_velocity) override
			{
				m_body->setLinearVelocity(ToBt(p_velocity));
			}

			void SetAngularVelocity(const OvMaths::FVector3& p_velocity) override
			{
				m_body->setAngularVelocity(ToBt(p_velocity));
			}

			void SetLinearFactor(const OvMaths::FVector3& p_factor) override
			{
				m_body->setLinearFactor(ToBt(p_factor));
			}

			void SetAngularFactor(const OvMaths::FVector3& p_factor) override
			{
				m_body->setAngularFactor(ToBt(p_factor));
			}

			void SetMass(float p_mass) override
			{
				m_inertialMass = p_mass;

				btVector3 inertia(0.0f, 0.0f, 0.0f);
				if (p_mass > 0.0f)
				{
					m_shape->calculateLocalInertia(p_mass, inertia);
				}

				m_body->setMassProps(p_mass, inertia);
				m_body->updateInertiaTensor();
			}

			void SetTrigger(bool p_trigger) override
			{
				if (p_trigger)
				{
					AddFlag(*m_body, btCollisionObject::CF_NO_CONTACT_RESPONSE);
				}
				else
				{
					RemoveFlag(*m_body, btCollisionObject::CF_NO_CONTACT_RESPONSE);
				}
			}

			void SetCollisionDetectionMode(bool p_continuous) override
			{
				if (p_continuous)
				{
					m_body->setCcdMotionThreshold(static_cast<btScalar>(1e-7));
					m_body->setCcdSweptSphereRadius(0.5f);
				}
				else
				{
					m_body->setCcdMotionThreshold(std::numeric_limits<float>::max());
					m_body->setCcdSweptSphereRadius(0.0f);
				}
			}

			void SetTransform(const OvMaths::FVector3& p_position, const OvMaths::FQuaternion& p_rotation) override
			{
				const btTransform transform = ToBt(p_position, p_rotation);
				m_body->setWorldTransform(transform);
				m_motion->setWorldTransform(transform);
			}

			void GetTransform(OvMaths::FVector3& p_position, OvMaths::FQuaternion& p_rotation) const override
			{
				const btTransform& transform = m_body->getWorldTransform();
				p_position = ToOv(transform.getOrigin());
				p_rotation = ToOv(transform.getRotation());
			}

			void SetUserPointer(void* p_userPointer) override
			{
				m_body->setUserPointer(p_userPointer);
			}

			void* GetUserPointer() const override
			{
				return m_body->getUserPointer();
			}

		private:
			std::unique_ptr<btCollisionShape> m_shape;
			std::unique_ptr<btDefaultMotionState> m_motion;
			std::unique_ptr<btRigidBody> m_body;
			float m_inertialMass = 1.0f;
			bool m_added = false;
		};

		class BulletWorld final : public IPhysicsWorld
		{
		public:
			explicit BulletWorld(const Settings::PhysicsSettings& p_settings) :
				m_collisionConfig(std::make_unique<btDefaultCollisionConfiguration>()),
				m_dispatcher(std::make_unique<btCollisionDispatcher>(m_collisionConfig.get())),
				m_broadphase(std::make_unique<btDbvtBroadphase>()),
				m_solver(std::make_unique<btSequentialImpulseConstraintSolver>()),
				m_world(std::make_unique<btDiscreteDynamicsWorld>(
					m_dispatcher.get(), m_broadphase.get(), m_solver.get(), m_collisionConfig.get()))
			{
				m_world->setGravity(ToBt(p_settings.gravity));
			}

			~BulletWorld() override
			{
				m_world.reset();
			}

			void SetGravity(const OvMaths::FVector3& p_gravity) override
			{
				m_world->setGravity(ToBt(p_gravity));
			}

			OvMaths::FVector3 GetGravity() const override
			{
				return ToOv(m_world->getGravity());
			}

			void Step(float p_deltaTime) override
			{
				for (auto& pair : m_pairs)
				{
					pair.second.seen = false;
				}

				m_world->stepSimulation(p_deltaTime, 0);

				for (int i = 0; i < m_dispatcher->getNumManifolds(); ++i)
				{
					btPersistentManifold* manifold = m_dispatcher->getManifoldByIndexInternal(i);
					if (manifold->getNumContacts() == 0)
					{
						continue;
					}

					void* objectA = manifold->getBody0()->getUserPointer();
					void* objectB = manifold->getBody1()->getUserPointer();
					if (!objectA || !objectB)
					{
						continue;
					}

					auto key = MakeKey(objectA, objectB);
					auto [iterator, inserted] = m_pairs.try_emplace(key);
					if (inserted)
					{
						iterator->second.started = true;
					}
					iterator->second.seen = true;
				}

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
				return std::make_unique<BulletBody>(
					MakeShape(p_shape),
					p_position,
					p_rotation,
					p_settings,
					p_kinematic ? 0.0f : p_mass
				);
			}

			void AddBody(IPhysicsBody& p_body) override
			{
				auto& body = static_cast<BulletBody&>(p_body);
				if (!body.IsAdded())
				{
					m_world->addRigidBody(&body.Native());
					body.MarkAdded(true);
				}
			}

			void RemoveBody(IPhysicsBody& p_body) override
			{
				auto& body = static_cast<BulletBody&>(p_body);
				if (body.IsAdded())
				{
					m_world->removeRigidBody(&body.Native());
					body.MarkAdded(false);
				}
			}

			RaycastResult Raycast(
				const OvMaths::FVector3& p_origin,
				const OvMaths::FVector3& p_direction,
				float p_distance
			) override
			{
				RaycastResult result;

				const OvMaths::FVector3 zeroVec = OvMaths::FVector3::Zero;
				
				if (p_direction == zeroVec)
				{
					return result;
				}

				const btVector3 origin = ToBt(p_origin);
				const btVector3 target = ToBt(p_origin + p_direction * p_distance);

				btCollisionWorld::ClosestRayResultCallback closest(origin, target);
				m_world->rayTest(origin, target, closest);

				if (!closest.hasHit())
				{
					return result;
				}

				result.first = const_cast<btCollisionObject*>(closest.m_collisionObject)->getUserPointer();

				btCollisionWorld::AllHitsRayResultCallback all(origin, target);
				m_world->rayTest(origin, target, all);

				for (int i = 0; i < all.m_collisionObjects.size(); ++i)
				{
					result.objects.push_back(all.m_collisionObjects[i]->getUserPointer());
				}

				return result;
			}

			void SetContactHandler(ContactHandler p_handler) override
			{
				m_contactHandler = std::move(p_handler);
			}

		private:
			struct PairState
			{
				bool seen = false;
				bool started = false;
			};

			static std::pair<void*, void*> MakeKey(void* p_a, void* p_b)
			{
				if (std::less<void*>()(p_b, p_a))
				{
					std::swap(p_a, p_b);
				}
				return { p_a, p_b };
			}

			std::unique_ptr<btDefaultCollisionConfiguration> m_collisionConfig;
			std::unique_ptr<btCollisionDispatcher> m_dispatcher;
			std::unique_ptr<btDbvtBroadphase> m_broadphase;
			std::unique_ptr<btSequentialImpulseConstraintSolver> m_solver;
			std::unique_ptr<btDiscreteDynamicsWorld> m_world;
			std::map<std::pair<void*, void*>, PairState> m_pairs;
			ContactHandler m_contactHandler;
		};
	}

	std::unique_ptr<IPhysicsWorld> CreateBulletWorld(const Settings::PhysicsSettings& p_settings)
	{
		return std::make_unique<BulletWorld>(p_settings);
	}
}