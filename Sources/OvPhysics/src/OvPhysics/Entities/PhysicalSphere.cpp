/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <PxPhysicsAPI.h>

#include <OvPhysics/Entities/PhysicalSphere.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;

OvPhysics::Entities::PhysicalSphere::PhysicalSphere(float p_radius) : PhysicalObject()
{
	CreateCollisionShape(p_radius);
	Init();
}

OvPhysics::Entities::PhysicalSphere::PhysicalSphere(OvMaths::FTransform & p_transform, float p_radius) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius);
	Init();
}

void OvPhysics::Entities::PhysicalSphere::SetRadius(float p_radius)
{
	if (p_radius != m_radius)
		RecreateCollisionShape(p_radius);
}

float OvPhysics::Entities::PhysicalSphere::GetRadius() const
{
	return m_radius;
}

void OvPhysics::Entities::PhysicalSphere::CreateCollisionShape(float p_radius)
{
	m_radius = p_radius;
}

void OvPhysics::Entities::PhysicalSphere::RecreateCollisionShape(float p_radius)
{
	m_radius = p_radius;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void OvPhysics::Entities::PhysicalSphere::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxSphereGeometry(m_radius), *m_material, true);
}

void OvPhysics::Entities::PhysicalSphere::UpdateShapeGeometry()
{
	const float radiusScale = std::max(std::max(m_scale.x, m_scale.y), m_scale.z);
	m_shape->setGeometry(physx::PxSphereGeometry(m_radius * radiusScale));
}
