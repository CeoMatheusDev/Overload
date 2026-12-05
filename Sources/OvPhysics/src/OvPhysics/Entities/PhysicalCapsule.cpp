/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <OvPhysics/Entities/PhysicalCapsule.h>

OvPhysics::Entities::PhysicalCapsule::PhysicalCapsule(float p_radius, float p_height) : PhysicalObject()
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

OvPhysics::Entities::PhysicalCapsule::PhysicalCapsule(OvMaths::FTransform& p_transform, float p_radius, float p_height) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

void OvPhysics::Entities::PhysicalCapsule::SetRadius(float p_radius)
{
	if (std::abs(p_radius - m_radius) > 0.001f)
		RecreateCollisionShape(p_radius, m_height);
}

void OvPhysics::Entities::PhysicalCapsule::SetHeight(float p_height)
{
	if (std::abs(p_height - m_height) > 0.001f)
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
	m_shapeDesc.type = Backend::ShapeDesc::EType::CAPSULE;
	m_shapeDesc.radius = p_radius;
	m_shapeDesc.height = p_height;
	m_shapeDesc.scaling = { 1.0f, 1.0f, 1.0f };
	m_radius = p_radius;
	m_height = p_height;
}

void OvPhysics::Entities::PhysicalCapsule::RecreateCollisionShape(float p_radius, float p_height)
{
	CreateCollisionShape(p_radius, p_height);
	RecreateBody();
}

void OvPhysics::Entities::PhysicalCapsule::SetLocalScaling(const OvMaths::FVector3& p_scaling)
{
	m_shapeDesc.scaling = {
		std::max(p_scaling.x, p_scaling.z),
		p_scaling.y,
		1.0f
	};
}