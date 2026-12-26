/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <PxPhysicsAPI.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/PhysicalMesh.h>
#include <OvPhysics/Tools/Conversion.h>
#include <OvPhysics/Tools/Cooking.h>

using namespace OvPhysics::Tools;

OvPhysics::Entities::PhysicalMesh::PhysicalMesh(const std::vector<OvMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices) : PhysicalObject()
{
	SetMesh(p_vertices, p_indices);
	Init();
}

OvPhysics::Entities::PhysicalMesh::PhysicalMesh(OvMaths::FTransform& p_transform) : PhysicalObject(p_transform)
{
	Init();
}

OvPhysics::Entities::PhysicalMesh::PhysicalMesh(OvMaths::FTransform& p_transform, const std::vector<OvMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices) : PhysicalObject(p_transform)
{
	SetMesh(p_vertices, p_indices);
	Init();
}

OvPhysics::Entities::PhysicalMesh::~PhysicalMesh()
{
	/* The shape references the cooked mesh, it has to be destroyed first */
	DestroyBody();

	if (m_triangleMesh)
	{
		m_triangleMesh->release();
		m_triangleMesh = nullptr;
	}
}

void OvPhysics::Entities::PhysicalMesh::SetMesh(const std::vector<OvMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices)
{
	if (!s_physics)
	{
		OVLOG_ERROR("PhysX physics SDK is not initialized, PhysicalMesh cannot be created");
		return;
	}

	physx::PxTriangleMesh* triangleMesh = Cooking::CreateTriangleMesh(*s_physics, s_tolerancesScale, p_vertices, p_indices);

	if (!triangleMesh)
		return;

	physx::PxTriangleMesh* previousTriangleMesh = m_triangleMesh;

	m_triangleMesh = triangleMesh;
	m_triangleCount = static_cast<std::uint32_t>(p_indices.size() / 3);

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
	else
	{
		/* The collider was created without geometry, it can now get its shape */
		AttachShape();
	}

	/* The previous mesh can only be released once the shape does not use it anymore */
	if (previousTriangleMesh)
		previousTriangleMesh->release();
}

bool OvPhysics::Entities::PhysicalMesh::HasMesh() const
{
	return m_triangleMesh != nullptr;
}

std::uint32_t OvPhysics::Entities::PhysicalMesh::GetTriangleCount() const
{
	return m_triangleCount;
}

bool OvPhysics::Entities::PhysicalMesh::SupportsDynamicSimulation() const
{
	/* PhysX only supports triangle meshes as static geometry */
	return false;
}

bool OvPhysics::Entities::PhysicalMesh::SupportsTrigger() const
{
	/* PhysX does not support trigger shapes made of a triangle mesh */
	return false;
}

void OvPhysics::Entities::PhysicalMesh::AttachShape()
{
	if (!m_actor)
		return;

	CreateShape();

	if (!m_shape)
		return;

	UpdateShapeGeometry();
	ApplyCollisionFilter();

	if (IsTrigger())
		SetTrigger(true);

	m_actor->attachShape(*m_shape);
	m_shape->userData = this;
	m_shape->release(); // The actor now owns the shape
}

void OvPhysics::Entities::PhysicalMesh::CreateShape()
{
	/* No geometry yet: the shape will be created by AttachShape once a mesh is cooked */
	if (!m_triangleMesh)
		return;

	m_shape = s_physics->createShape(physx::PxTriangleMeshGeometry(m_triangleMesh), *m_material, true);
}

void OvPhysics::Entities::PhysicalMesh::UpdateShapeGeometry()
{
	if (!m_shape || !m_triangleMesh)
		return;

	/* Meshes are scaled through a PxMeshScale instead of being re-cooked */
	m_shape->setGeometry(physx::PxTriangleMeshGeometry
	(
		m_triangleMesh,
		physx::PxMeshScale(Conversion::ToPxVector3(m_scale), physx::PxQuat(physx::PxIdentity))
	));
}
