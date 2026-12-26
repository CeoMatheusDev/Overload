/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <PxPhysicsAPI.h>

#include <OvPhysics/Entities/PhysicalCapsule.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;

OvPhysics::Entities::PhysicalCapsule::PhysicalCapsule(float p_radius, float p_height) : PhysicalObject()
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

OvPhysics::Entities::PhysicalCapsule::PhysicalCapsule(OvMaths::FTransform & p_transform, float p_radius, float p_height) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

void OvPhysics::Entities::PhysicalCapsule::SetRadius(float p_radius)
{
	RecreateCollisionShape(p_radius, m_height);
}

void OvPhysics::Entities::PhysicalCapsule::SetHeight(float p_height)
{
	RecreateCollisionShape(m_radius, p_height);
}

float OvPhysics::Entities::PhysicalCapsule::GetRadius() const
{
	return m_radius;
}

float OvPhysics::Entities::PhysicalCapsule::GetHeight() const
{
	return m_height;
}

void OvPhysics::Entities::PhysicalCapsule::CreateCollisionShape(float p_radius, float p_height)
{
	m_radius = p_radius;
	m_height = p_height;
}

void OvPhysics::Entities::PhysicalCapsule::RecreateCollisionShape(float p_radius, float p_height)
{
	m_radius = p_radius;
	m_height = p_height;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void OvPhysics::Entities::PhysicalCapsule::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxCapsuleGeometry(m_radius, m_height * 0.5f), *m_material, true);

	if (m_shape)
	{
		/*
		* A PxCapsuleGeometry is aligned along the X axis, while the capsules of the engine are
		* aligned along the Y axis (just like the ones rendered by the debug shape renderer and
		* Bullet's btCapsuleShape). A +90 degrees rotation around Z turns the shape back to Y.
		*/
		m_shape->setLocalPose(physx::PxTransform(physx::PxQuat(physx::PxHalfPi, physx::PxVec3(0.0f, 0.0f, 1.0f))));
	}
}

void OvPhysics::Entities::PhysicalCapsule::UpdateShapeGeometry()
{
	const float radiusScale = std::max(m_scale.x, m_scale.z);
	m_shape->setGeometry(physx::PxCapsuleGeometry
	(
		m_radius * radiusScale,
		m_height * 0.5f * m_scale.y
	));
}
