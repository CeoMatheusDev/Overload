/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <bullet/btBulletCollisionCommon.h>

#include <OvPhysics/Entities/PhysicalCapsule.h>
#include <OvPhysics/Tools/Conversion.h>

namespace
{
	constexpr float kMinDimension = 1e-4f;
}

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
	p_radius = std::max(std::abs(p_radius), kMinDimension);

	if (p_radius != m_radius)
		RecreateCollisionShape(p_radius, m_height);
}

void OvPhysics::Entities::PhysicalCapsule::SetHeight(float p_height)
{
	p_height = std::max(p_height, 0.f);

	if (p_height != m_height)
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
	m_radius = std::max(std::abs(p_radius), kMinDimension);
	m_height = std::max(p_height, 0.f);

	m_shape = std::make_unique<btCapsuleShape>(m_radius, m_height);
}

void OvPhysics::Entities::PhysicalCapsule::RecreateCollisionShape(float p_radius, float p_height)
{
	CreateCollisionShape(p_radius, p_height);
	RecreateBody();
}

void OvPhysics::Entities::PhysicalCapsule::SetLocalScaling(const OvMaths::FVector3 & p_scaling)
{
	m_shape->setLocalScaling({ std::max(p_scaling.x, p_scaling.z), p_scaling.y, 1.0f });
}
