/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvPhysics/Entities/PhysicalBox.h>

OvPhysics::Entities::PhysicalBox::PhysicalBox(const OvMaths::FVector3& p_size) : PhysicalObject()
{
	CreateCollisionShape(p_size);
	Init();
}

OvPhysics::Entities::PhysicalBox::PhysicalBox(OvMaths::FTransform& p_transform, const OvMaths::FVector3& p_size) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_size);
	Init();
}

void OvPhysics::Entities::PhysicalBox::SetSize(const OvMaths::FVector3& p_size)
{
	if (m_size != p_size)
		RecreateCollisionShape(p_size);
}

OvMaths::FVector3 OvPhysics::Entities::PhysicalBox::GetSize() const
{
	return m_size;
}

void OvPhysics::Entities::PhysicalBox::CreateCollisionShape(const OvMaths::FVector3& p_size)
{
	m_shapeDesc.type = Backend::ShapeDesc::EType::BOX;
	m_shapeDesc.halfExtents = p_size;
	m_size = p_size;
}

void OvPhysics::Entities::PhysicalBox::RecreateCollisionShape(const OvMaths::FVector3& p_size)
{
	CreateCollisionShape(p_size);
	RecreateBody();
}

void OvPhysics::Entities::PhysicalBox::SetLocalScaling(const OvMaths::FVector3& p_scaling)
{
	m_shapeDesc.scaling = { std::abs(p_scaling.x), std::abs(p_scaling.y), std::abs(p_scaling.z) };
}