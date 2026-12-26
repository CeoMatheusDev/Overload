/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <PxPhysicsAPI.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/Joint.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;
using namespace OvPhysics::Settings;

namespace
{
	/*
	* Builds the geometry of an additional shape, applying the scale of the physical object so
	* that compound shapes follow the transform of their owner, just like the main shape does.
	*/
	physx::PxGeometryHolder MakeShapeGeometry(const ShapeSettings& p_settings, const OvMaths::FVector3& p_scale)
	{
		const float scaleX = std::max(std::abs(p_scale.x), 0.001f);
		const float scaleY = std::max(std::abs(p_scale.y), 0.001f);
		const float scaleZ = std::max(std::abs(p_scale.z), 0.001f);

		switch (p_settings.type)
		{
		case EShapeType::SPHERE:
		{
			const float radiusScale = std::max(scaleX, std::max(scaleY, scaleZ));
			return physx::PxGeometryHolder(physx::PxSphereGeometry(std::max(p_settings.radius * radiusScale, 0.001f)));
		}

		case EShapeType::CAPSULE:
		{
			const float radiusScale = std::max(scaleX, scaleZ);
			return physx::PxGeometryHolder(physx::PxCapsuleGeometry
			(
				std::max(p_settings.radius * radiusScale, 0.001f),
				std::max(p_settings.height * 0.5f * scaleY, 0.001f)
			));
		}

		case EShapeType::BOX:
		default:
			return physx::PxGeometryHolder(physx::PxBoxGeometry
			(
				std::max(p_settings.size.x * scaleX, 0.001f),
				std::max(p_settings.size.y * scaleY, 0.001f),
				std::max(p_settings.size.z * scaleZ, 0.001f)
			));
		}
	}
}

physx::PxPhysics* OvPhysics::Entities::PhysicalObject::s_physics = nullptr;
physx::PxTolerancesScale OvPhysics::Entities::PhysicalObject::s_tolerancesScale;
OvPhysics::Settings::CollisionMatrix OvPhysics::Entities::PhysicalObject::s_collisionMatrix;

OvTools::Eventing::Event<OvPhysics::Entities::PhysicalObject&>	OvPhysics::Entities::PhysicalObject::CreatedEvent;
OvTools::Eventing::Event<OvPhysics::Entities::PhysicalObject&>	OvPhysics::Entities::PhysicalObject::DestroyedEvent;
OvTools::Eventing::Event<physx::PxRigidActor&>					OvPhysics::Entities::PhysicalObject::ConsiderEvent;
OvTools::Eventing::Event<physx::PxRigidActor&>					OvPhysics::Entities::PhysicalObject::UnconsiderEvent;

OvPhysics::Entities::PhysicalObject::PhysicalObject() :
	m_transform(new OvMaths::FTransform()),
	m_internalTransform(true)
{
}

OvPhysics::Entities::PhysicalObject::PhysicalObject(OvMaths::FTransform& p_transform) :
	m_transform(&p_transform),
	m_internalTransform(false)
{
}

OvPhysics::Entities::PhysicalObject::~PhysicalObject()
{
	/* Lets the physics engine know that the object is being destroyed, and that its listeners
	 * cannot be safely invoked anymore (see PhysicsEngine::Unconsider) */
	m_destroying = true;

	DestroyBody();

	/* Joints cannot outlive the objects they link */
	{
		const std::vector<Joint*> joints = m_joints;
		m_joints.clear();

		for (Joint* joint : joints)
			joint->OnObjectDestroyed(*this);
	}

	PhysicalObject::DestroyedEvent.Invoke(*this);

	if (m_internalTransform)
		delete m_transform;
}

void OvPhysics::Entities::PhysicalObject::Init()
{
	PhysicalObject::CreatedEvent.Invoke(*this);
	CreateBody({});
}

void OvPhysics::Entities::PhysicalObject::AddForce(const OvMaths::FVector3& p_force)
{
	if (IsBodyInScene())
		m_body->addForce(Conversion::ToPxVector3(p_force), physx::PxForceMode::eFORCE);
}

void OvPhysics::Entities::PhysicalObject::AddImpulse(const OvMaths::FVector3& p_impulse)
{
	if (IsBodyInScene())
	{
		/*
		* PhysX applies eIMPULSE forces through a per-step velocity modification, which means
		* the velocity only changes on the next simulate() call. Bullet's applyCentralImpulse
		* is instantaneous, so the impulse is converted to a velocity change right away.
		*/
		const physx::PxReal inverseMass = m_body->getInvMass();
		const physx::PxVec3 velocity = m_body->getLinearVelocity();
		m_body->setLinearVelocity(velocity + Conversion::ToPxVector3(p_impulse) * inverseMass);
	}
}

void OvPhysics::Entities::PhysicalObject::ClearForces()
{
	if (IsBodyInScene())
	{
		m_body->clearForce();
		m_body->clearTorque();
	}
}

float OvPhysics::Entities::PhysicalObject::GetMass() const
{
	return m_mass;
}

const OvPhysics::Entities::PhysicalObject::ECollisionDetectionMode& OvPhysics::Entities::PhysicalObject::GetCollisionDetectionMode() const
{
	return m_collisionMode;
}

float OvPhysics::Entities::PhysicalObject::GetBounciness() const
{
	return m_material ? m_material->getRestitution() : 0.0f;
}

float OvPhysics::Entities::PhysicalObject::GetFriction() const
{
	return m_material ? m_material->getDynamicFriction() : 0.0f;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearVelocity() const
{
	return m_body ? Conversion::ToOvVector3(m_body->getLinearVelocity()) : OvMaths::FVector3::Zero;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularVelocity() const
{
	return m_body ? Conversion::ToOvVector3(m_body->getAngularVelocity()) : OvMaths::FVector3::Zero;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearFactor() const
{
	return m_linearFactor;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularFactor() const
{
	return m_angularFactor;
}

bool OvPhysics::Entities::PhysicalObject::IsTrigger() const
{
	return m_trigger;
}

bool OvPhysics::Entities::PhysicalObject::IsKinematic() const
{
	return m_kinematic;
}

bool OvPhysics::Entities::PhysicalObject::IsStatic() const
{
	return !SupportsDynamicSimulation() || (!m_kinematic && m_mass <= 0.0f);
}

bool OvPhysics::Entities::PhysicalObject::SupportsDynamicSimulation() const
{
	return true;
}

bool OvPhysics::Entities::PhysicalObject::SupportsTrigger() const
{
	return true;
}

OvPhysics::Entities::PhysicalObject::EActivationState OvPhysics::Entities::PhysicalObject::GetActivationState() const
{
	return m_activationState;
}

std::uint32_t OvPhysics::Entities::PhysicalObject::GetLayer() const
{
	return m_layer;
}

OvMaths::FTransform& OvPhysics::Entities::PhysicalObject::GetTransform()
{
	return *m_transform;
}

void OvPhysics::Entities::PhysicalObject::SetMass(float p_mass)
{
	const bool wasStatic = IsStatic();

	m_mass = p_mass;

	/* PhysX needs a dedicated static actor when the mass reaches zero */
	if (IsStatic() != wasStatic)
		RecreateBody();
	else
		ApplyInertia();
}

void OvPhysics::Entities::PhysicalObject::SetCollisionDetectionMode(ECollisionDetectionMode p_mode)
{
	m_collisionMode = p_mode;

	if (m_body)
		m_body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_CCD, p_mode == ECollisionDetectionMode::CONTINUOUS);
}

void OvPhysics::Entities::PhysicalObject::SetBounciness(float p_bounciness)
{
	if (m_material)
		m_material->setRestitution(p_bounciness);
}

void OvPhysics::Entities::PhysicalObject::SetFriction(float p_friction)
{
	if (m_material)
	{
		m_material->setDynamicFriction(p_friction);
		m_material->setStaticFriction(p_friction);
	}
}

void OvPhysics::Entities::PhysicalObject::SetLinearVelocity(const OvMaths::FVector3& p_linearVelocity)
{
	if (IsBodyInScene())
		m_body->setLinearVelocity(Conversion::ToPxVector3(p_linearVelocity));
}

void OvPhysics::Entities::PhysicalObject::SetAngularVelocity(const OvMaths::FVector3& p_angularVelocity)
{
	if (IsBodyInScene())
		m_body->setAngularVelocity(Conversion::ToPxVector3(p_angularVelocity));
}

void OvPhysics::Entities::PhysicalObject::SetLinearFactor(const OvMaths::FVector3& p_linearFactor)
{
	m_linearFactor = p_linearFactor;
	ApplyVelocityFactors();
}

void OvPhysics::Entities::PhysicalObject::SetAngularFactor(const OvMaths::FVector3& p_angularFactor)
{
	m_angularFactor = p_angularFactor;
	ApplyVelocityFactors();
}

void OvPhysics::Entities::PhysicalObject::SetTrigger(bool p_trigger)
{
	/*
	* PhysX does not accept every geometry as a trigger shape (Triangle meshes for instance).
	* PhysX would reject the trigger flag after the simulation flag has been disabled, leaving
	* the object without any collision at all, so the request is discarded instead.
	*/
	if (p_trigger && !SupportsTrigger())
	{
		OVLOG_WARNING("The shape of this physical object cannot be a trigger, the request is ignored");

		/* The shape has to keep its simulation flag, or the object would lose its collisions */
		m_trigger = false;

		if (m_shape)
			ApplyShapeFlags(*m_shape);

		for (ExtraShape& extraShape : m_extraShapes)
			if (extraShape.shape)
				ApplyShapeFlags(*extraShape.shape);

		return;
	}

	m_trigger = p_trigger;

	if (m_shape)
		ApplyShapeFlags(*m_shape);

	/* Every shape of a compound collider has to be a trigger */
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyShapeFlags(*extraShape.shape);
}

void OvPhysics::Entities::PhysicalObject::ApplyShapeFlags(physx::PxShape& p_shape) const
{
	/* eSIMULATION_SHAPE and eTRIGGER_SHAPE are mutually exclusive */
	if (m_trigger)
	{
		p_shape.setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
		p_shape.setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);
	}
	else
	{
		p_shape.setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
		p_shape.setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, true);
	}
}

void OvPhysics::Entities::PhysicalObject::SetKinematic(bool p_kinematic)
{
	if (m_kinematic == p_kinematic)
		return;

	m_kinematic = p_kinematic;

	if (m_kinematic)
	{
		ClearForces();
		SetLinearVelocity(OvMaths::FVector3::Zero);
		SetAngularVelocity(OvMaths::FVector3::Zero);
	}

	/* Kinematic bodies are always dynamic: the actor has to be recreated */
	RecreateBody();
}

void OvPhysics::Entities::PhysicalObject::SetActivationState(EActivationState p_activationState)
{
	m_activationState = p_activationState;

	if (IsBodyInScene())
	{
		switch (p_activationState)
		{
		case EActivationState::ACTIVE:
			m_body->wakeUp();
			m_body->setSleepThreshold(m_defaultSleepThreshold);
			break;
		case EActivationState::SLEEPING:
			m_body->putToSleep();
			break;
		case EActivationState::LOOKING_FOR_SLEEP:
			m_body->wakeUp();
			m_body->setSleepThreshold(m_defaultSleepThreshold);
			break;
		case EActivationState::ALWAYS_ACTIVE:
			m_body->wakeUp();
			m_body->setSleepThreshold(0.0f);
			break;
		case EActivationState::ALWAYS_SLEEPING:
			m_body->putToSleep();
			break;
		}
	}
}

void OvPhysics::Entities::PhysicalObject::SetLayer(std::uint32_t p_layer)
{
	m_layer = std::min(p_layer, Settings::CollisionMatrix::kMaxLayers - 1);
	ApplyCollisionFilter();
}

void OvPhysics::Entities::PhysicalObject::SetEnabled(bool p_enabled)
{
	m_enabled = p_enabled;

	if (!m_enabled)
		Unconsider();
	else
		Consider();
}

bool OvPhysics::Entities::PhysicalObject::IsEnabled() const
{
	return m_enabled;
}

void OvPhysics::Entities::PhysicalObject::UpdatePhysicsTransform()
{
	if (!m_actor)
		return;

	const physx::PxTransform pose = Conversion::ToPxTransform(*m_transform);

	if (m_kinematic)
	{
		/* PhysX requires the body to be in a scene to receive a kinematic target */
		if (m_body && m_considered)
			m_body->setKinematicTarget(pose);
	}
	else
	{
		/* autowake is disabled: the transform is pushed every frame and must not wake sleeping bodies */
		m_actor->setGlobalPose(pose, false);
	}

	if (OvMaths::FVector3::Distance(m_transform->GetWorldScale(), m_previousScale) >= 0.01f)
	{
		m_previousScale = m_transform->GetWorldScale();
		SetLocalScaling({ std::abs(m_previousScale.x), std::abs(m_previousScale.y), std::abs(m_previousScale.z) });
	}
}

void OvPhysics::Entities::PhysicalObject::UpdateFTransform()
{
	if (m_actor && !m_kinematic)
	{
		/* PhysX works with world transforms, so the result is written back the same way. Writing
		 * it as a local transform would shift any physical object that has a parent. */
		const physx::PxTransform& result = m_actor->getGlobalPose();

		if (m_transform->HasParent())
		{
			m_transform->SetWorldPosition(Conversion::ToOvVector3(result.p));
			m_transform->SetWorldRotation(Conversion::ToOvQuaternion(result.q));
		}
		else
		{
			m_transform->SetLocalPosition(Conversion::ToOvVector3(result.p));
			m_transform->SetLocalRotation(Conversion::ToOvQuaternion(result.q));
		}

		ApplyVelocityFactors();
	}
}

void OvPhysics::Entities::PhysicalObject::SetLocalScaling(const OvMaths::FVector3& p_scaling)
{
	m_scale = p_scaling;

	if (m_shape)
	{
		UpdateShapeGeometry();
		UpdateExtraShapes();
		ApplyInertia();
	}
}

void OvPhysics::Entities::PhysicalObject::ApplyInertia()
{
	if (!m_body)
		return;

	if (m_kinematic)
	{
		/* Kinematic bodies have an infinite mass */
		m_body->setMass(0.0f);
		m_body->setMassSpaceInertiaTensor(physx::PxVec3(0.0f, 0.0f, 0.0f));
	}
	else
	{
		physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_body, std::max(0.0f, m_mass));
	}
}

/*
* PhysX has no equivalent of Bullet's linear/angular factor (which scales the body's
* inverse mass per axis). The closest behaviour is to clamp the velocity components
* every frame, which locks an axis when its factor is 0 and leaves the body untouched
* when all the factors are 1.
*/
void OvPhysics::Entities::PhysicalObject::ApplyVelocityFactors()
{
	if (!IsBodyInScene() || m_kinematic)
		return;

	physx::PxVec3 linearVelocity = m_body->getLinearVelocity();
	linearVelocity.x *= m_linearFactor.x;
	linearVelocity.y *= m_linearFactor.y;
	linearVelocity.z *= m_linearFactor.z;
	m_body->setLinearVelocity(linearVelocity, false);

	physx::PxVec3 angularVelocity = m_body->getAngularVelocity();
	angularVelocity.x *= m_angularFactor.x;
	angularVelocity.y *= m_angularFactor.y;
	angularVelocity.z *= m_angularFactor.z;
	m_body->setAngularVelocity(angularVelocity, false);
}

/*
* PhysX decides whether two shapes interact through their simulation filter data. The first
* word holds the layer of the shape (as a single bit) and the second one the mask of every
* layer it is allowed to collide with, taken from the collision matrix of the engine. The
* filter shader only has to check both words to know if a pair is allowed.
*/
void OvPhysics::Entities::PhysicalObject::ApplyCollisionFilter()
{
	if (m_shape)
		ApplyShapeFilter(*m_shape);

	/* Every shape of a compound collider shares the layer of its owner */
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyShapeFilter(*extraShape.shape);
}

void OvPhysics::Entities::PhysicalObject::ApplyShapeFilter(physx::PxShape& p_shape) const
{
	const std::uint32_t layer = std::min(m_layer, Settings::CollisionMatrix::kMaxLayers - 1);

	physx::PxFilterData filterData;
	filterData.word0 = 1u << layer;
	filterData.word1 = s_collisionMatrix.GetCollisionMask(layer);
	filterData.word2 = 0;
	filterData.word3 = 0;

	p_shape.setSimulationFilterData(filterData);
	p_shape.setQueryFilterData(filterData);
}

/*
* Additional shapes are attached to the same rigid actor as the main shape, which is what
* turns a physical object into a compound collider. They are created from the settings of
* the shape and keep the actor owning them (Just like the main shape).
*/
physx::PxShape* OvPhysics::Entities::PhysicalObject::CreateExtraShape(const Settings::ShapeSettings& p_shapeSettings) const
{
	if (!s_physics || !m_material)
		return nullptr;

	return s_physics->createShape(MakeShapeGeometry(p_shapeSettings, m_scale).any(), *m_material, true);
}

void OvPhysics::Entities::PhysicalObject::ApplyExtraShapeGeometry(physx::PxShape& p_shape, const Settings::ShapeSettings& p_shapeSettings) const
{
	p_shape.setGeometry(MakeShapeGeometry(p_shapeSettings, m_scale).any());

	const OvMaths::FVector3 scaledPosition = OvMaths::FVector3
	{
		p_shapeSettings.position.x * m_scale.x,
		p_shapeSettings.position.y * m_scale.y,
		p_shapeSettings.position.z * m_scale.z
	};

	physx::PxQuat rotation = Conversion::ToPxQuaternion(p_shapeSettings.rotation);

	/* The capsules of the engine are aligned along the Y axis, while PhysX aligns them along X */
	if (p_shapeSettings.type == EShapeType::CAPSULE)
		rotation = rotation * physx::PxQuat(physx::PxHalfPi, physx::PxVec3(0.0f, 0.0f, 1.0f));

	p_shape.setLocalPose(physx::PxTransform(Conversion::ToPxVector3(scaledPosition), rotation));
}

void OvPhysics::Entities::PhysicalObject::AttachExtraShapes()
{
	if (!m_actor)
		return;

	for (ExtraShape& extraShape : m_extraShapes)
	{
		physx::PxShape* shape = CreateExtraShape(extraShape.settings);

		if (!shape)
		{
			OVLOG_WARNING("Failed to create an additional shape for a PhysicalObject");
			continue;
		}

		ApplyExtraShapeGeometry(*shape, extraShape.settings);
		ApplyShapeFilter(*shape);
		ApplyShapeFlags(*shape);

		shape->userData = this;

		m_actor->attachShape(*shape);
		shape->release(); // The actor now owns the shape

		extraShape.shape = shape;
	}
}

void OvPhysics::Entities::PhysicalObject::UpdateExtraShapes()
{
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyExtraShapeGeometry(*extraShape.shape, extraShape.settings);
}

std::uint32_t OvPhysics::Entities::PhysicalObject::AddShape(const Settings::ShapeSettings& p_shapeSettings)
{
	const std::uint32_t id = m_nextShapeId++;

	ExtraShape extraShape;
	extraShape.id = id;
	extraShape.settings = p_shapeSettings;
	extraShape.shape = nullptr;

	/* The shape is created right away when the body exists, and attached by AttachExtraShapes
	 * when the body is (re)created */
	if (m_actor)
	{
		if (physx::PxShape* shape = CreateExtraShape(p_shapeSettings))
		{
			ApplyExtraShapeGeometry(*shape, p_shapeSettings);
			ApplyShapeFilter(*shape);
			ApplyShapeFlags(*shape);
			shape->userData = this;

			m_actor->attachShape(*shape);
			shape->release();

			extraShape.shape = shape;

			ApplyInertia();
		}
		else
		{
			OVLOG_WARNING("Failed to create an additional shape for a PhysicalObject");
		}
	}

	m_extraShapes.push_back(extraShape);

	return id;
}

void OvPhysics::Entities::PhysicalObject::RemoveShape(std::uint32_t p_shapeId)
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	if (it == m_extraShapes.end())
		return;

	if (m_actor && it->shape)
		m_actor->detachShape(*it->shape); // The shape is released along with its detached data

	m_extraShapes.erase(it);

	ApplyInertia();
}

void OvPhysics::Entities::PhysicalObject::SetShape(std::uint32_t p_shapeId, const Settings::ShapeSettings& p_shapeSettings)
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	if (it == m_extraShapes.end())
	{
		OVLOG_WARNING("Trying to edit an unknown shape of a PhysicalObject");
		return;
	}

	it->settings = p_shapeSettings;

	if (it->shape)
	{
		ApplyExtraShapeGeometry(*it->shape, p_shapeSettings);
		ApplyInertia();
	}
}

bool OvPhysics::Entities::PhysicalObject::HasShape(std::uint32_t p_shapeId) const
{
	return std::any_of(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});
}

const OvPhysics::Settings::ShapeSettings* OvPhysics::Entities::PhysicalObject::GetShape(std::uint32_t p_shapeId) const
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	return it == m_extraShapes.end() ? nullptr : &it->settings;
}

std::vector<std::uint32_t> OvPhysics::Entities::PhysicalObject::GetShapeIds() const
{
	std::vector<std::uint32_t> result;
	result.reserve(m_extraShapes.size());

	for (const ExtraShape& extraShape : m_extraShapes)
		result.push_back(extraShape.id);

	return result;
}

std::uint32_t OvPhysics::Entities::PhysicalObject::GetShapeCount() const
{
	return static_cast<std::uint32_t>(m_extraShapes.size()) + (m_shape ? 1 : 0);
}

void OvPhysics::Entities::PhysicalObject::Consider()
{
	if (!m_considered && m_actor)
	{
		m_considered = true;

		/* The transform may have changed since the actor has been created */
		m_actor->setGlobalPose(Conversion::ToPxTransform(*m_transform), false);

		ConsiderEvent.Invoke(*m_actor);
	}
}

void OvPhysics::Entities::PhysicalObject::Unconsider()
{
	if (m_considered)
	{
		m_considered = false;

		if (m_actor)
			UnconsiderEvent.Invoke(*m_actor);
	}
}

void OvPhysics::Entities::PhysicalObject::RecreateBody()
{
	CreateBody(DestroyBody());
}

bool OvPhysics::Entities::PhysicalObject::IsBodyInScene() const
{
	return m_body != nullptr && m_considered;
}

void OvPhysics::Entities::PhysicalObject::CreateBody(const Settings::BodySettings& p_bodySettings)
{
	if (!s_physics)
	{
		OVLOG_ERROR("PhysX physics SDK is not initialized, PhysicalObject cannot be created");
		return;
	}

	m_material = s_physics->createMaterial(0.5f, 0.5f, p_bodySettings.restitution);
	m_material->setDynamicFriction(p_bodySettings.friction);
	m_material->setStaticFriction(p_bodySettings.friction);
	m_material->setFrictionCombineMode(physx::PxCombineMode::eAVERAGE);
	m_material->setRestitutionCombineMode(physx::PxCombineMode::eAVERAGE);

	/* The shapes are created from the size of the object, and then scaled using the scale of
	 * the transform. Keeping the current scale here makes sure that recreating a body (mass,
	 * kinematic, ...) does not reset the shape to its unscaled geometry */
	const OvMaths::FVector3 worldScale = m_transform->GetWorldScale();
	m_scale = { std::abs(worldScale.x), std::abs(worldScale.y), std::abs(worldScale.z) };
	m_previousScale = worldScale;

	CreateShape();

	/* A shape may legitimately be missing at this point: mesh colliders are created before
	 * their cooked geometry is known, and receive their shape later (see PhysicalMesh::SetMesh) */
	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyCollisionFilter();
	}
	else
	{
		OVLOG_WARNING("Creating a PhysicalObject without a shape (Missing or invalid geometry)");
	}

	const physx::PxTransform pose = Conversion::ToPxTransform(*m_transform);

	if (IsStatic())
	{
		physx::PxRigidStatic* rigidStatic = s_physics->createRigidStatic(pose);
		m_actor = rigidStatic;
		m_body = nullptr;
	}
	else
	{
		m_body = s_physics->createRigidDynamic(pose);
		m_actor = m_body;
	}

	if (m_shape)
	{
		m_actor->attachShape(*m_shape);
		m_shape->userData = this;
		m_shape->release(); // The actor now owns the shape
	}

	AttachExtraShapes();

	m_actor->userData = this;

	m_linearFactor = p_bodySettings.linearFactor;
	m_angularFactor = p_bodySettings.angularFactor;

	if (m_body)
	{
		if (m_enabled)
		{
			m_body->setLinearVelocity(Conversion::ToPxVector3(p_bodySettings.linearVelocity));
			m_body->setAngularVelocity(Conversion::ToPxVector3(p_bodySettings.angularVelocity));
		}

		m_body->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, m_kinematic);

		ApplyInertia();

		m_defaultSleepThreshold = m_body->getSleepThreshold();
	}

	if (p_bodySettings.isTrigger)
		SetTrigger(true);

	if (m_body)
		SetCollisionDetectionMode(m_collisionMode);

	m_activationState = EActivationState::ALWAYS_ACTIVE;

	if (m_enabled)
		Consider();

	/* The activation state can only be applied once the body has been added to the scene */
	if (m_body && m_considered)
		SetActivationState(m_activationState);
}

physx::PxRigidActor* OvPhysics::Entities::PhysicalObject::GetActor() const
{
	return m_actor;
}

const physx::PxTolerancesScale& OvPhysics::Entities::PhysicalObject::GetTolerancesScale()
{
	return s_tolerancesScale;
}

void OvPhysics::Entities::PhysicalObject::RegisterJoint(Joint& p_joint)
{
	if (std::find(m_joints.begin(), m_joints.end(), &p_joint) == m_joints.end())
		m_joints.push_back(&p_joint);
}

void OvPhysics::Entities::PhysicalObject::UnregisterJoint(Joint& p_joint)
{
	m_joints.erase(std::remove(m_joints.begin(), m_joints.end(), &p_joint), m_joints.end());
}

OvPhysics::Settings::BodySettings OvPhysics::Entities::PhysicalObject::DestroyBody()
{
	/* The joints referencing this body cannot survive its destruction */
	{
		const std::vector<Joint*> joints = m_joints;

		for (Joint* joint : joints)
			joint->Invalidate();
	}

	BodySettings result
	{
		GetLinearVelocity(),
		GetAngularVelocity(),
		m_linearFactor,
		m_angularFactor,
		GetBounciness(),
		GetFriction(),
		m_trigger,
		m_kinematic
	};

	Unconsider();

	if (m_actor)
	{
		m_actor->release(); // Releases the main shape and the additional shapes as well
		m_actor = nullptr;
	}

	m_body = nullptr;
	m_shape = nullptr;

	/* The shapes are owned by the actor, so the pointers are only kept for re-creation */
	for (ExtraShape& extraShape : m_extraShapes)
		extraShape.shape = nullptr;

	if (m_material)
	{
		m_material->release();
		m_material = nullptr;
	}

	return result;
}

physx::PxRigidDynamic& OvPhysics::Entities::PhysicalObject::GetBody()
{
	return *m_body;
}
