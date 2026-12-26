/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <PxPhysicsAPI.h>

#include <OvPhysics/Entities/PhysicalBox.h>
#include <OvPhysics/Tools/Conversion.h>

using namespace OvPhysics::Tools;

OvPhysics::Entities::PhysicalBox::PhysicalBox(const OvMaths::FVector3& p_size) : PhysicalObject()
{
	CreateCollisionShape(p_size);
	Init();
}

OvPhysics::Entities::PhysicalBox::PhysicalBox(OvMaths::FTransform & p_transform, const OvMaths::FVector3& p_size) : PhysicalObject(p_transform)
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
	m_size = p_size;
}

void OvPhysics::Entities::PhysicalBox::RecreateCollisionShape(const OvMaths::FVector3& p_size)
{
	m_size = p_size;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void OvPhysics::Entities::PhysicalBox::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxBoxGeometry(Conversion::ToPxVector3(m_size)), *m_material, true);
}

void OvPhysics::Entities::PhysicalBox::UpdateShapeGeometry()
{
	const OvMaths::FVector3 halfExtents
	(
		m_size.x * m_scale.x,
		m_size.y * m_scale.y,
		m_size.z * m_scale.z
	);

	m_shape->setGeometry(physx::PxBoxGeometry(Conversion::ToPxVector3(halfExtents)));
}
