/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <bullet/btBulletCollisionCommon.h>

#include <OvPhysics/Entities/PhysicalCylinder.h>
#include <OvPhysics/Tools/Conversion.h>

namespace
{
	constexpr float kMinDimension = 1e-4f;
}

OvPhysics::Entities::PhysicalCylinder::PhysicalCylinder(float p_radius, float p_height) : PhysicalObject()
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

OvPhysics::Entities::PhysicalCylinder::PhysicalCylinder(OvMaths::FTransform & p_transform, float p_radius, float p_height) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

void OvPhysics::Entities::PhysicalCylinder::SetRadius(float p_radius)
{
	p_radius = std::max(std::abs(p_radius), kMinDimension);

	if (p_radius != m_radius)
		RecreateCollisionShape(p_radius, m_height);
}

void OvPhysics::Entities::PhysicalCylinder::SetHeight(float p_height)
{
	p_height = std::max(std::abs(p_height), kMinDimension);

	if (p_height != m_height)
		RecreateCollisionShape(m_radius, p_height);
}

float OvPhysics::Entities::PhysicalCylinder::GetRadius() const
{
	return m_radius;
}

float OvPhysics::Entities::PhysicalCylinder::GetHeight() const
{
	return m_height;
}

void OvPhysics::Entities::PhysicalCylinder::CreateCollisionShape(float p_radius, float p_height)
{
	m_radius = std::max(std::abs(p_radius), kMinDimension);
	m_height = std::max(std::abs(p_height), kMinDimension);

	/* btCylinderShape takes half extents; its axis is Y */
	const OvMaths::FVector3 halfExtents{ m_radius, m_height * 0.5f, m_radius };
	m_shape = std::make_unique<btCylinderShape>(OvPhysics::Tools::Conversion::ToBtVector3(halfExtents));
}

void OvPhysics::Entities::PhysicalCylinder::RecreateCollisionShape(float p_radius, float p_height)
{
	CreateCollisionShape(p_radius, p_height);
	RecreateBody();
}

void OvPhysics::Entities::PhysicalCylinder::SetLocalScaling(const OvMaths::FVector3 & p_scaling)
{
	/* Uniform radial scaling (x/z) like the capsule: Bullet cylinders do
	 * not support independent x/z scaling well. */
	const float radialScale = std::max(p_scaling.x, p_scaling.z);
	m_shape->setLocalScaling({ radialScale, p_scaling.y, radialScale });
}
