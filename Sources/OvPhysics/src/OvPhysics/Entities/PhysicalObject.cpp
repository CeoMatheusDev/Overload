/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#include <bullet/btBulletCollisionCommon.h>
#include <bullet/btBulletDynamicsCommon.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;
using namespace OvPhysics::Settings;

OvTools::Eventing::Event<OvPhysics::Entities::PhysicalObject&>	OvPhysics::Entities::PhysicalObject::CreatedEvent;
OvTools::Eventing::Event<OvPhysics::Entities::PhysicalObject&>	OvPhysics::Entities::PhysicalObject::DestroyedEvent;
OvTools::Eventing::Event<btRigidBody&>							OvPhysics::Entities::PhysicalObject::ConsiderEvent;
OvTools::Eventing::Event<btRigidBody&>							OvPhysics::Entities::PhysicalObject::UnconsiderEvent;

namespace
{
	constexpr float kSleepingLinearThreshold = 0.1f;
	constexpr float kSleepingAngularThreshold = 0.1f;
	constexpr float kTransformEpsilon = 1e-4f;

	void AddFlag(btCollisionObject& p_object, btCollisionObject::CollisionFlags p_flag)
	{
		p_object.setCollisionFlags(p_object.getCollisionFlags() | p_flag);
	}

	void RemoveFlag(btCollisionObject& p_object, btCollisionObject::CollisionFlags p_flag)
	{
		p_object.setCollisionFlags(p_object.getCollisionFlags() & ~p_flag);
	}

}

OvPhysics::Entities::PhysicalObject::PhysicalObject() :
	m_internalTransformStorage(std::make_unique<OvMaths::FTransform>()),
	m_transform(m_internalTransformStorage.get()),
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
	if (m_body)
		DestroyBody();

	PhysicalObject::DestroyedEvent.Invoke(*this);

	/* The internally managed transform is owned by m_internalTransformStorage
	 * and released automatically. */
}

void OvPhysics::Entities::PhysicalObject::Init()
{
	PhysicalObject::CreatedEvent.Invoke(*this);

	/* Seed the initial BodySettings from the member values: the engine (and
	 * derived classes/users) may have configured them before the body exists,
	 * e.g. the default activation state derived from PhysicsSettings. */
	BodySettings settings;
	settings.restitution = m_bounciness;
	settings.friction = m_friction;
	settings.isTrigger = m_trigger;
	settings.isKinematic = m_kinematic;
	settings.linearDamping = m_linearDamping;
	settings.angularDamping = m_angularDamping;
	settings.gravityScale = m_gravityScale;
	settings.activationState = static_cast<int>(m_activationState);
	settings.collisionGroup = m_collisionGroup;
	settings.collisionMask = m_collisionMask;

	CreateBody(settings);
}

void OvPhysics::Entities::PhysicalObject::AddForce(const OvMaths::FVector3& p_force)
{
	if (!m_body)
		return;

	WakeUpBody();
	m_body->applyCentralForce(Conversion::ToBtVector3(p_force));
}

void OvPhysics::Entities::PhysicalObject::AddTorque(const OvMaths::FVector3& p_torque)
{
	if (!m_body)
		return;

	WakeUpBody();
	m_body->applyTorque(Conversion::ToBtVector3(p_torque));
}

void OvPhysics::Entities::PhysicalObject::AddImpulse(const OvMaths::FVector3& p_impulse)
{
	if (!m_body)
		return;

	WakeUpBody();
	m_body->applyCentralImpulse(Conversion::ToBtVector3(p_impulse));
}

void OvPhysics::Entities::PhysicalObject::AddImpulseAtPosition(const OvMaths::FVector3& p_impulse, const OvMaths::FVector3& p_worldPosition)
{
	if (!m_body)
		return;

	WakeUpBody();
	const btVector3 relativePosition = Conversion::ToBtVector3(p_worldPosition) - m_body->getCenterOfMassPosition();
	m_body->applyImpulse(Conversion::ToBtVector3(p_impulse), relativePosition);
}

void OvPhysics::Entities::PhysicalObject::WakeUp()
{
	WakeUpBody();
}

void OvPhysics::Entities::PhysicalObject::WakeUpBody()
{
	if (m_body && m_activationState != EActivationState::ALWAYS_SLEEPING)
		m_body->activate();
}

void OvPhysics::Entities::PhysicalObject::ClearForces()
{
	if (m_body)
		m_body->clearForces();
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
	return m_bounciness;
}

float OvPhysics::Entities::PhysicalObject::GetFriction() const
{
	return m_friction;
}

float OvPhysics::Entities::PhysicalObject::GetLinearDamping() const
{
	return m_linearDamping;
}

float OvPhysics::Entities::PhysicalObject::GetAngularDamping() const
{
	return m_angularDamping;
}

float OvPhysics::Entities::PhysicalObject::GetGravityScale() const
{
	return m_gravityScale;
}

int OvPhysics::Entities::PhysicalObject::GetCollisionGroup() const
{
	return m_collisionGroup;
}

int OvPhysics::Entities::PhysicalObject::GetCollisionMask() const
{
	return m_collisionMask;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearVelocity() const
{
	if (!m_body)
		return OvMaths::FVector3::Zero;

	return Conversion::ToOvVector3(m_body->getLinearVelocity());
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularVelocity() const
{
	if (!m_body)
		return OvMaths::FVector3::Zero;

	return Conversion::ToOvVector3(m_body->getAngularVelocity());
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearFactor() const
{
	if (!m_body)
		return OvMaths::FVector3::One;

	return Conversion::ToOvVector3(m_body->getLinearFactor());
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularFactor() const
{
	if (!m_body)
		return OvMaths::FVector3::One;

	return Conversion::ToOvVector3(m_body->getAngularFactor());
}

bool OvPhysics::Entities::PhysicalObject::IsTrigger() const
{
	return m_trigger;
}

bool OvPhysics::Entities::PhysicalObject::IsKinematic() const
{
	return m_kinematic;
}

bool OvPhysics::Entities::PhysicalObject::IsSleeping() const
{
	if (!m_body)
		return false;

	return m_body->getActivationState() == static_cast<int>(EActivationState::SLEEPING);
}

bool OvPhysics::Entities::PhysicalObject::IsImmovable() const
{
	if (m_kinematic || m_mass <= 0.f)
		return true;

	/* Static planes (ground planes) are immovable regardless of the requested mass */
	return m_shape && m_shape->getShapeType() == STATIC_PLANE_PROXYTYPE;
}

OvPhysics::Entities::PhysicalObject::EActivationState OvPhysics::Entities::PhysicalObject::GetActivationState() const
{
	if (!m_body)
		return m_activationState;

	return static_cast<EActivationState>(m_body->getActivationState());
}

OvMaths::FTransform& OvPhysics::Entities::PhysicalObject::GetTransform()
{
	return *m_transform;
}

void OvPhysics::Entities::PhysicalObject::SetMass(float p_mass)
{
	m_mass = std::max(0.f, p_mass);
	ApplyInertia();
	WakeUpBody();
}

void OvPhysics::Entities::PhysicalObject::SetCollisionDetectionMode(ECollisionDetectionMode p_mode)
{
	m_collisionMode = p_mode;
	ApplyCollisionDetectionMode();
}

void OvPhysics::Entities::PhysicalObject::ApplyCollisionDetectionMode()
{
	if (!m_body)
		return;

	switch (m_collisionMode)
	{
	case ECollisionDetectionMode::DISCRETE:
		m_body->setCcdMotionThreshold(std::numeric_limits<float>::max());
		m_body->setCcdSweptSphereRadius(0.0f);
		break;
	case ECollisionDetectionMode::CONTINUOUS:
	{
		m_body->setCcdMotionThreshold(static_cast<btScalar>(1e-7));

		/* Derive the swept-sphere radius from the shape instead of a hardcoded
		 * value, so CCD also works for small/large shapes. */
		float sweptRadius = 0.5f;

		if (m_shape)
		{
			btVector3 boundingCenter;
			btScalar boundingRadius = 0.f;
			m_shape->getBoundingSphere(boundingCenter, boundingRadius);

			/* Finite shapes only: static planes report an unbounded sphere. */
			if (std::isfinite(boundingRadius) && boundingRadius > 0.f && boundingRadius < 1e20f)
				sweptRadius = std::max(boundingRadius * 0.5f, 0.01f);
		}

		m_body->setCcdSweptSphereRadius(sweptRadius);
		break;
	}
	}
}

void OvPhysics::Entities::PhysicalObject::SetBounciness(float p_bounciness)
{
	m_bounciness = std::max(0.f, p_bounciness);

	if (m_body)
		m_body->setRestitution(m_bounciness);
}

void OvPhysics::Entities::PhysicalObject::SetFriction(float p_friction)
{
	m_friction = std::max(0.f, p_friction);

	if (m_body)
		m_body->setFriction(m_friction);
}

void OvPhysics::Entities::PhysicalObject::SetLinearDamping(float p_linearDamping)
{
	m_linearDamping = std::clamp(p_linearDamping, 0.f, 1.f);

	if (m_body)
		m_body->setDamping(m_linearDamping, m_angularDamping);
}

void OvPhysics::Entities::PhysicalObject::SetAngularDamping(float p_angularDamping)
{
	m_angularDamping = std::clamp(p_angularDamping, 0.f, 1.f);

	if (m_body)
		m_body->setDamping(m_linearDamping, m_angularDamping);
}

void OvPhysics::Entities::PhysicalObject::SetGravityScale(float p_gravityScale)
{
	m_gravityScale = std::max(0.f, p_gravityScale);

	if (m_body)
		m_body->setGravity(Conversion::ToBtVector3(m_worldGravity * m_gravityScale));
}

void OvPhysics::Entities::PhysicalObject::SetCollisionGroup(int p_group)
{
	m_collisionGroup = p_group;

	/* The broadphase stores the filter on the proxy created when the body
	 * enters the world, so re-register the body to pick the change up. */
	if (m_body && m_considered)
	{
		Unconsider();
		Consider();
	}
}

void OvPhysics::Entities::PhysicalObject::SetCollisionMask(int p_mask)
{
	m_collisionMask = p_mask;

	if (m_body && m_considered)
	{
		Unconsider();
		Consider();
	}
}

void OvPhysics::Entities::PhysicalObject::SetLinearVelocity(const OvMaths::FVector3 & p_linearVelocity)
{
	if (!m_body)
		return;

	WakeUpBody();
	m_body->setLinearVelocity(Conversion::ToBtVector3(p_linearVelocity));
}

void OvPhysics::Entities::PhysicalObject::SetAngularVelocity(const OvMaths::FVector3 & p_angularVelocity)
{
	if (!m_body)
		return;

	WakeUpBody();
	m_body->setAngularVelocity(Conversion::ToBtVector3(p_angularVelocity));
}

void OvPhysics::Entities::PhysicalObject::SetLinearFactor(const OvMaths::FVector3 & p_linearFactor)
{
	if (m_body)
		m_body->setLinearFactor(Conversion::ToBtVector3(p_linearFactor));
}

void OvPhysics::Entities::PhysicalObject::SetAngularFactor(const OvMaths::FVector3 & p_angularFactor)
{
	if (m_body)
		m_body->setAngularFactor(Conversion::ToBtVector3(p_angularFactor));
}

void OvPhysics::Entities::PhysicalObject::SetTrigger(bool p_trigger)
{
	m_trigger = p_trigger;

	if (!m_body)
		return;

	if (p_trigger)
		AddFlag(*m_body, btCollisionObject::CF_NO_CONTACT_RESPONSE);
	else
		RemoveFlag(*m_body, btCollisionObject::CF_NO_CONTACT_RESPONSE);
}

void OvPhysics::Entities::PhysicalObject::SetKinematic(bool p_kinematic)
{
	m_kinematic = p_kinematic;

	if (!m_body)
		return;

	if (m_kinematic)
	{
		ClearForces();
		m_body->setLinearVelocity(Conversion::ToBtVector3(OvMaths::FVector3::Zero));
		m_body->setAngularVelocity(Conversion::ToBtVector3(OvMaths::FVector3::Zero));
		AddFlag(*m_body, btCollisionObject::CF_KINEMATIC_OBJECT);
	}
	else
	{
		RemoveFlag(*m_body, btCollisionObject::CF_KINEMATIC_OBJECT);
	}

	/* Toggle mass/inertia in place instead of destroying and recreating the
	 * Bullet body: contacts, sleeping state and settings are preserved. */
	ApplyInertia();

	if (m_kinematic)
		WakeUpBody();
	else
		ApplyActivationState();
}

void OvPhysics::Entities::PhysicalObject::SetActivationState(EActivationState p_activationState)
{
	m_activationState = p_activationState;
	ApplyActivationState();
}

void OvPhysics::Entities::PhysicalObject::ApplyActivationState()
{
	if (m_body)
		m_body->setActivationState(static_cast<int>(m_activationState));
}

void OvPhysics::Entities::PhysicalObject::SetDefaultActivationState(EActivationState p_activationState)
{
	/* Called by the PhysicsEngine when the object is first considered,
	 * before its body exists. Only seeds the state applied at creation. */
	m_activationState = p_activationState;
}

void OvPhysics::Entities::PhysicalObject::SetWorldGravity(const OvMaths::FVector3& p_gravity)
{
	m_worldGravity = p_gravity;

	if (m_body)
		m_body->setGravity(Conversion::ToBtVector3(m_worldGravity * m_gravityScale));
}

void OvPhysics::Entities::PhysicalObject::SetEnabled(bool p_enabled)
{
	m_enabled = p_enabled;

	if (!m_body)
		return;

	if (!m_enabled)
		Unconsider();
	else
		Consider();
}

bool OvPhysics::Entities::PhysicalObject::IsEnabled() const
{
	return m_enabled;
}

void OvPhysics::Entities::PhysicalObject::UpdateBtTransform(float)
{
	if (!m_body || !m_transform)
		return;

	/* Shape scaling: adjust the local scaling and inertia in place.
	 * Recreating the whole body for a scale change (previous behaviour)
	 * dropped contacts and every non-serialized body setting. */
	const OvMaths::FVector3 worldScale = m_transform->GetWorldScale();
	const float scaleReference = std::max({ std::abs(worldScale.x), std::abs(worldScale.y), std::abs(worldScale.z), 1.0f });

	if (OvMaths::FVector3::Distance(worldScale, m_previousScale) > kTransformEpsilon * scaleReference)
	{
		m_previousScale = worldScale;
		SetLocalScaling({ std::abs(worldScale.x), std::abs(worldScale.y), std::abs(worldScale.z) });
		ApplyInertia();
	}

	const OvMaths::FVector3 worldPosition = m_transform->GetWorldPosition();
	const OvMaths::FQuaternion worldRotation = m_transform->GetWorldRotation();

	if (m_kinematic)
	{
		/* Bullet drives kinematic bodies through their motion state:
		 * btDiscreteDynamicsWorld::saveKinematicState (called by
		 * stepSimulation) reads the motion state's transform, derives the
		 * body velocity from the movement since the previous interpolation
		 * transform, and uses it for contact friction/impulses. Setting only
		 * the rigid body's world transform (previous behaviour) was silently
		 * overwritten from the stale motion state every step, leaving the
		 * body at its creation transform with zero velocity: kinematic
		 * platforms neither moved nor carried anything. */
		const btTransform btTransform = Conversion::ToBtTransform(*m_transform);

		if (m_motion)
			m_motion->setWorldTransform(btTransform);

		m_body->setWorldTransform(btTransform);
		WakeUpBody();
	}
	else if (IsImmovable())
	{
		/* Static bodies rigidly follow their transform (e.g. a platform
		 * parented to a moving actor). */
		m_body->setWorldTransform(Conversion::ToBtTransform(*m_transform));
	}
	else
	{
		/* Dynamic bodies: only teleport the Bullet body when the FTransform
		 * was actually moved externally (script/editor) since the last
		 * physics write-back. Blindly overwriting the world transform every
		 * frame fought the solver, broke interpolation and prevented sleep. */
		const btTransform& bodyTransform = m_body->getWorldTransform();
		const OvMaths::FVector3 bodyPosition = Conversion::ToOvVector3(bodyTransform.getOrigin());
		const OvMaths::FQuaternion bodyRotation = Conversion::ToOvQuaternion(bodyTransform.getRotation());

		const bool externallyMoved =
			OvMaths::FVector3::Distance(worldPosition, bodyPosition) > kTransformEpsilon ||
			OvMaths::FQuaternion::AngularDistance(worldRotation, bodyRotation) > kTransformEpsilon;

		if (externallyMoved)
		{
			m_body->setWorldTransform(Conversion::ToBtTransform(*m_transform));
			WakeUpBody();
		}
	}

	m_previousWorldPosition = worldPosition;
	m_previousWorldRotation = worldRotation;
	m_hasPreviousTransform = true;
}

void OvPhysics::Entities::PhysicalObject::UpdateFTransform()
{
	if (!m_body || m_kinematic || IsImmovable())
		return;

	const btTransform& result = m_body->getWorldTransform();
	const OvMaths::FVector3 position = Conversion::ToOvVector3(result.getOrigin());
	const OvMaths::FQuaternion rotation = Conversion::ToOvQuaternion(result.getRotation());

	/* Write back in *world* space: SetLocalPosition/SetLocalRotation here
	 * (previous behaviour) teleported child actors by their parent's
	 * transform every frame. SetWorld* converts back to local properly. */
	if (OvMaths::FVector3::Distance(position, m_transform->GetWorldPosition()) > 1e-6f)
		m_transform->SetWorldPosition(position);

	if (OvMaths::FQuaternion::AngularDistance(rotation, m_transform->GetWorldRotation()) > 1e-6f)
		m_transform->SetWorldRotation(rotation);

	m_previousWorldPosition = position;
	m_previousWorldRotation = rotation;
	m_hasPreviousTransform = true;
}

void OvPhysics::Entities::PhysicalObject::RecreateBody()
{
	CreateBody(DestroyBody());
}

void OvPhysics::Entities::PhysicalObject::ApplyInertia()
{
	if (!m_body)
		return;

	const bool immovable = IsImmovable();
	const float effectiveMass = immovable ? 0.f : m_mass;

	m_body->setMassProps(
		effectiveMass,
		immovable ? btVector3(0.0f, 0.0f, 0.0f) : Conversion::ToBtVector3(CalculateInertia()));
}

void OvPhysics::Entities::PhysicalObject::Consider()
{
	if (!m_considered && m_body)
	{
		m_considered = true;
		ConsiderEvent.Invoke(*m_body);
	}
}

void OvPhysics::Entities::PhysicalObject::Unconsider()
{
	if (m_considered && m_body)
	{
		m_considered = false;
		UnconsiderEvent.Invoke(*m_body);
	}
}

void OvPhysics::Entities::PhysicalObject::CreateBody(const Settings::BodySettings & p_bodySettings)
{
	m_bounciness = p_bodySettings.restitution;
	m_friction = p_bodySettings.friction;
	m_linearDamping = p_bodySettings.linearDamping;
	m_angularDamping = p_bodySettings.angularDamping;
	m_gravityScale = p_bodySettings.gravityScale;
	m_collisionGroup = p_bodySettings.collisionGroup;
	m_collisionMask = p_bodySettings.collisionMask;
	m_trigger = p_bodySettings.isTrigger;
	m_activationState = static_cast<EActivationState>(p_bodySettings.activationState);

	m_motion = std::make_unique<btDefaultMotionState>(Conversion::ToBtTransform(*m_transform));

	btRigidBody::btRigidBodyConstructionInfo constructionInfo{ 0.0f, m_motion.get(), m_shape.get(), btVector3(0.0f, 0.0f, 0.0f) };
	m_body = std::make_unique<btRigidBody>(constructionInfo);

	ApplyInertia();

	m_body->setRestitution(m_bounciness);
	m_body->setFriction(m_friction);
	m_body->setDamping(m_linearDamping, m_angularDamping);
	m_body->setLinearVelocity(Conversion::ToBtVector3(p_bodySettings.linearVelocity));
	m_body->setAngularVelocity(Conversion::ToBtVector3(p_bodySettings.angularVelocity));
	m_body->setLinearFactor(Conversion::ToBtVector3(p_bodySettings.linearFactor));
	m_body->setAngularFactor(Conversion::ToBtVector3(p_bodySettings.angularFactor));
	m_body->setSleepingThresholds(kSleepingLinearThreshold, kSleepingAngularThreshold);
	m_body->setUserPointer(this);

	AddFlag(*m_body, btCollisionObject::CF_CUSTOM_MATERIAL_CALLBACK);

	if (m_trigger)
		AddFlag(*m_body, btCollisionObject::CF_NO_CONTACT_RESPONSE);

	if (m_kinematic)
		AddFlag(*m_body, btCollisionObject::CF_KINEMATIC_OBJECT);

	m_body->setGravity(Conversion::ToBtVector3(m_worldGravity * m_gravityScale));

	ApplyCollisionDetectionMode();
	ApplyActivationState();

	m_previousScale = m_transform->GetWorldScale();
	m_previousWorldPosition = m_transform->GetWorldPosition();
	m_previousWorldRotation = m_transform->GetWorldRotation();
	m_hasPreviousTransform = true;

	if (m_enabled)
		Consider();
}

OvPhysics::Settings::BodySettings OvPhysics::Entities::PhysicalObject::DestroyBody()
{
	if (!m_body)
		return {};

	BodySettings result
	{
		Conversion::ToOvVector3(m_body->getLinearVelocity()),
		Conversion::ToOvVector3(m_body->getAngularVelocity()),
		Conversion::ToOvVector3(m_body->getLinearFactor()),
		Conversion::ToOvVector3(m_body->getAngularFactor()),
		m_bounciness,
		m_friction,
		m_trigger,
		m_kinematic,
		m_linearDamping,
		m_angularDamping,
		m_gravityScale,
		static_cast<int>(m_activationState),
		m_collisionGroup,
		m_collisionMask
	};

	Unconsider();

	m_body.reset();
	m_motion.reset();

	return result;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::CalculateInertia() const
{
	btVector3 result = { 0.f, 0.f, 0.f };

	if (m_shape && m_mass > 0.0f)
		m_shape->calculateLocalInertia(m_mass, result);

	return Conversion::ToOvVector3(result);
}

btRigidBody& OvPhysics::Entities::PhysicalObject::GetBody()
{
	return *m_body;
}
