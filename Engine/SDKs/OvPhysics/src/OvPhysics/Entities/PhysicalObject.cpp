/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/PhysicalObject.h>
#include <OvPhysics/Core/PhysicsEngine.h>

namespace OvPhysics::Entities
{
	OvTools::Eventing::Event<PhysicalObject&> PhysicalObject::CreatedEvent;
	OvTools::Eventing::Event<PhysicalObject&> PhysicalObject::DestroyedEvent;
	OvTools::Eventing::Event<Backend::IPhysicsBody&> PhysicalObject::ConsiderEvent;
	OvTools::Eventing::Event<Backend::IPhysicsBody&> PhysicalObject::UnconsiderEvent;
}

using namespace OvPhysics::Settings;
using namespace OvPhysics::Backend;

OvPhysics::Entities::PhysicalObject::PhysicalObject() :
	m_transform(new OvMaths::FTransform()),
	m_internalTransform(true)
{
	CollisionStartEvent += [this](OvPhysics::Entities::PhysicalObject& otherPhysicalObject)
	{
		UpdateBackendTransform();
	};
}

OvPhysics::Entities::PhysicalObject::PhysicalObject(OvMaths::FTransform& p_transform) :
	m_transform(&p_transform),
	m_internalTransform(false)
{

}

OvPhysics::Entities::PhysicalObject::~PhysicalObject()
{
	DestroyBody();
	PhysicalObject::DestroyedEvent.Invoke(*this);

	if (m_internalTransform)
		delete m_transform;
}

void OvPhysics::Entities::PhysicalObject::Init()
{
	PhysicalObject::CreatedEvent.Invoke(*this);

	m_previousScale = m_transform->GetWorldScale();
	CreateBody({});
}

void OvPhysics::Entities::PhysicalObject::AddForce(const OvMaths::FVector3& p_force)
{
	if (m_body)
		m_body->ApplyForce(p_force);
}

void OvPhysics::Entities::PhysicalObject::AddImpulse(const OvMaths::FVector3& p_impulse)
{
	if (m_body)
		m_body->ApplyImpulse(p_impulse);
}

void OvPhysics::Entities::PhysicalObject::ClearForces()
{
	if (m_body)
		m_body->ClearForces();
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
	return m_body ? m_body->GetBounciness() : 0.0f;
}

float OvPhysics::Entities::PhysicalObject::GetFriction() const
{
	return m_body ? m_body->GetFriction() : 0.5f;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearVelocity() const
{
	return m_body ? m_body->GetLinearVelocity() : OvMaths::FVector3::Zero;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularVelocity() const
{
	return m_body ? m_body->GetAngularVelocity() : OvMaths::FVector3::Zero;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetLinearFactor() const
{
	return m_body ? m_body->GetLinearFactor() : OvMaths::FVector3::One;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::GetAngularFactor() const
{
	return m_body ? m_body->GetAngularFactor() : OvMaths::FVector3::One;
}

bool OvPhysics::Entities::PhysicalObject::IsTrigger() const
{
	return m_trigger;
}

bool OvPhysics::Entities::PhysicalObject::IsKinematic() const
{
	return m_kinematic;
}

OvPhysics::Entities::PhysicalObject::EActivationState OvPhysics::Entities::PhysicalObject::GetActivationState() const
{
	if (!m_body)
		return EActivationState::ALWAYS_ACTIVE;
	return static_cast<EActivationState>(m_body->GetActivationState());
}

OvMaths::FTransform& OvPhysics::Entities::PhysicalObject::GetTransform()
{
	return *m_transform;
}

void OvPhysics::Entities::PhysicalObject::SetMass(float p_mass)
{
	m_mass = p_mass;
	ApplyInertia();
}

void OvPhysics::Entities::PhysicalObject::SetCollisionDetectionMode(ECollisionDetectionMode p_mode)
{
	m_collisionMode = p_mode;

	if (m_body)
	{
		if (m_collisionMode == ECollisionDetectionMode::DISCRETE)
		{
			m_body->SetCollisionDetectionMode(false);
		}
		else
		{
			m_body->SetCollisionDetectionMode(true);
		}
	}
}

void OvPhysics::Entities::PhysicalObject::SetBounciness(float p_bounciness)
{
	if (m_body)
		m_body->SetBounciness(p_bounciness);
}

void OvPhysics::Entities::PhysicalObject::SetFriction(float p_friction)
{
	if (m_body)
		m_body->SetFriction(p_friction);
}

void OvPhysics::Entities::PhysicalObject::SetLinearVelocity(const OvMaths::FVector3& p_linearVelocity)
{
	if (m_body)
		m_body->SetLinearVelocity(p_linearVelocity);
}

void OvPhysics::Entities::PhysicalObject::SetAngularVelocity(const OvMaths::FVector3& p_angularVelocity)
{
	if (m_body)
		m_body->SetAngularVelocity(p_angularVelocity);
}

void OvPhysics::Entities::PhysicalObject::SetLinearFactor(const OvMaths::FVector3& p_linearFactor)
{
	if (m_body)
		m_body->SetLinearFactor(p_linearFactor);
}

void OvPhysics::Entities::PhysicalObject::SetAngularFactor(const OvMaths::FVector3& p_angularFactor)
{
	if (m_body)
		m_body->SetAngularFactor(p_angularFactor);
}

void OvPhysics::Entities::PhysicalObject::SetTrigger(bool p_trigger)
{
	m_trigger = p_trigger;
	if (m_body)
		m_body->SetTrigger(p_trigger);
}

void OvPhysics::Entities::PhysicalObject::SetKinematic(bool p_kinematic)
{
	m_kinematic = p_kinematic;

	if (m_kinematic)
	{
		ClearForces();
		SetLinearVelocity(OvMaths::FVector3::Zero);
		SetAngularVelocity(OvMaths::FVector3::Zero);
	}

	RecreateBody();
}

void OvPhysics::Entities::PhysicalObject::SetActivationState(EActivationState p_activationState)
{
	if (m_body)
		m_body->SetActivationState(static_cast<int>(p_activationState));
}

void OvPhysics::Entities::PhysicalObject::SetEnabled(bool p_enabled)
{
	m_enabled = p_enabled;

	if (!m_enabled)
		this->Unconsider();
	else
		this->Consider();
}

bool OvPhysics::Entities::PhysicalObject::IsEnabled() const
{
	return m_enabled;
}

void OvPhysics::Entities::PhysicalObject::UpdateBackendTransform()
{
	if (!m_body) return;
	m_body->SetTransform(m_transform->GetWorldPosition(), m_transform->GetWorldRotation());

	if (OvMaths::FVector3::Distance(m_transform->GetWorldScale(), m_previousScale) >= 0.01f)
	{
		m_previousScale = m_transform->GetWorldScale();
		RecreateBody();
	}
}

void OvPhysics::Entities::PhysicalObject::UpdateFromBackendTransform()
{
	if (!m_body || m_kinematic) return;
	
	OvMaths::FVector3 position;
	OvMaths::FQuaternion rotation;
	m_body->GetTransform(position, rotation);
	m_transform->SetLocalPosition(position);
	m_transform->SetLocalRotation(rotation);
}

void OvPhysics::Entities::PhysicalObject::RecreateBody()
{
	CreateBody(DestroyBody());
}

void OvPhysics::Entities::PhysicalObject::ApplyInertia()
{
	if (m_body)
	{
		m_body->SetMass(m_kinematic ? 0.0f : std::max(0.0000001f, m_mass));
	}
}

void OvPhysics::Entities::PhysicalObject::Consider()
{
	if (m_body && !m_considered)
	{
		m_considered = true;
		ConsiderEvent.Invoke(*m_body);
	}
}

void OvPhysics::Entities::PhysicalObject::Unconsider()
{
	if (m_body && m_considered)
	{
		m_considered = false;
		UnconsiderEvent.Invoke(*m_body);
	}
}

void OvPhysics::Entities::PhysicalObject::CreateBody(const Settings::BodySettings& p_bodySettings)
{
	auto* world = Backend::ActiveWorld();
	if (!world) return; // No PhysicsEngine: the object stays inert.

	// Applied here so that a new body never needs a second rebuild, which would
	// discard forces that have not been simulated yet.
	SetLocalScaling({ std::abs(m_previousScale.x), std::abs(m_previousScale.y), std::abs(m_previousScale.z) });

	const float mass = m_kinematic ? 0.0f : std::max(0.0000001f, m_mass);

	m_body = world->CreateBody(m_shapeDesc, m_transform->GetWorldPosition(), m_transform->GetWorldRotation(), p_bodySettings, mass, m_kinematic);
	m_body->SetUserPointer(this);
	m_body->SetTrigger(m_trigger);
	m_body->SetCollisionDetectionMode(m_collisionMode == ECollisionDetectionMode::CONTINUOUS);
	m_body->SetActivationState(static_cast<int>(EActivationState::ALWAYS_ACTIVE));

	if (m_enabled)
		Consider();
}

OvPhysics::Settings::BodySettings OvPhysics::Entities::PhysicalObject::DestroyBody()
{
	// Without a body, keep the BodySettings defaults.
	BodySettings result;

	if (m_body)
	{
		result = {
			GetLinearVelocity(),
			GetAngularVelocity(),
			GetLinearFactor(),
			GetAngularFactor(),
			GetBounciness(),
			GetFriction(),
			IsTrigger(),
			IsKinematic()
		};
	}

	Unconsider();
	m_considered = false;

	m_body.reset();

	return result;
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalObject::CalculateInertia() const
{
	// Simple inertia approximation based on shape type and mass
	OvMaths::FVector3 result = OvMaths::FVector3::Zero;

	if (m_mass <= 0.0f)
		return result;

	switch (m_shapeDesc.type)
	{
	case ShapeDesc::EType::BOX:
	{
		// Box inertia: (1/12) * m * (3*w^2 + h^2 + 3*d^2) for half extents w,h,d
		const float wx = m_shapeDesc.halfExtents.x * std::abs(m_shapeDesc.scaling.x);
		const float hy = m_shapeDesc.halfExtents.y * std::abs(m_shapeDesc.scaling.y);
		const float dz = m_shapeDesc.halfExtents.z * std::abs(m_shapeDesc.scaling.z);
		result = OvMaths::FVector3(
			m_mass * (1.0f / 3.0f) * (hy * hy + dz * dz),
			m_mass * (1.0f / 3.0f) * (wx * wx + dz * dz),
			m_mass * (1.0f / 3.0f) * (wx * wx + hy * hy)
		);
		break;
	}
	case ShapeDesc::EType::SPHERE:
	{
		// Sphere: I = (2/5) * m * r^2
		const float maxScale = std::max(m_shapeDesc.scaling.x, std::max(m_shapeDesc.scaling.y, m_shapeDesc.scaling.z));
		const float r = m_shapeDesc.radius * maxScale;
		const float i = 0.4f * m_mass * r * r;
		result = OvMaths::FVector3(i, i, i);
		break;
	}
	case ShapeDesc::EType::CAPSULE:
	{
		// Capsule cylinder+sphere approximation
		const float maxScale = std::max(m_shapeDesc.scaling.x, m_shapeDesc.scaling.z);
		const float r = m_shapeDesc.radius * maxScale;
		const float h = m_shapeDesc.height * std::abs(m_shapeDesc.scaling.y) * 0.5f;
		// Cylinder: I_cyl = (1/12)*m*(3*r^2 + h^2) for axis perpendicular
		// Sphere caps contribution: (2/5)*m*r^2
		const float iCylinder = (1.0f / 12.0f) * m_mass * (3.0f * r * r + h * h);
		const float iSphere = 0.4f * m_mass * r * r;
		const float i = iCylinder + iSphere;
		result = OvMaths::FVector3(i, i, i);
		break;
	}
	default:
		break;
	}

	return result;
}