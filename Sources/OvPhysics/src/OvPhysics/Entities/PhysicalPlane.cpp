/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <bullet/btBulletCollisionCommon.h>

#include <OvPhysics/Entities/PhysicalPlane.h>
#include <OvPhysics/Tools/Conversion.h>

OvPhysics::Entities::PhysicalPlane::PhysicalPlane() : PhysicalObject()
{
	CreateCollisionShape();
	Init();
}

OvPhysics::Entities::PhysicalPlane::PhysicalPlane(OvMaths::FTransform & p_transform) : PhysicalObject(p_transform)
{
	CreateCollisionShape();
	Init();
}

void OvPhysics::Entities::PhysicalPlane::CreateCollisionShape()
{
	m_shape = std::make_unique<btStaticPlaneShape>(
		OvPhysics::Tools::Conversion::ToBtVector3(OvMaths::FVector3::Up),
		0.f);
}

void OvPhysics::Entities::PhysicalPlane::SetLocalScaling(const OvMaths::FVector3&)
{
	/* An infinite plane has no meaningful local scaling: intentionally ignored. */
}
