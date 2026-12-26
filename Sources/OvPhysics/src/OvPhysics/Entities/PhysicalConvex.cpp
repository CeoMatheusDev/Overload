/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <PxPhysicsAPI.h>

#include <OvDebug/Logger.h>
#include <OvPhysics/Entities/PhysicalConvex.h>
#include <OvPhysics/Tools/Conversion.h>
#include <OvPhysics/Tools/Cooking.h>

using namespace OvPhysics::Tools;

OvPhysics::Entities::PhysicalConvex::PhysicalConvex(const std::vector<OvMaths::FVector3>& p_vertices) : PhysicalObject()
{
	SetVertices(p_vertices);
	Init();
}

OvPhysics::Entities::PhysicalConvex::PhysicalConvex(OvMaths::FTransform& p_transform) : PhysicalObject(p_transform)
{
	Init();
}

OvPhysics::Entities::PhysicalConvex::PhysicalConvex(OvMaths::FTransform& p_transform, const std::vector<OvMaths::FVector3>& p_vertices) : PhysicalObject(p_transform)
{
	SetVertices(p_vertices);
	Init();
}

OvPhysics::Entities::PhysicalConvex::~PhysicalConvex()
{
	/* The shape references the cooked mesh, it has to be destroyed first */
	DestroyBody();

	if (m_convexMesh)
	{
		m_convexMesh->release();
		m_convexMesh = nullptr;
	}
}

void OvPhysics::Entities::PhysicalConvex::SetVertices(const std::vector<OvMaths::FVector3>& p_vertices)
{
	if (!s_physics)
	{
		OVLOG_ERROR("PhysX physics SDK is not initialized, PhysicalConvex cannot be created");
		return;
	}

	physx::PxConvexMesh* convexMesh = Cooking::CreateConvexMesh(*s_physics, s_tolerancesScale, p_vertices);

	if (!convexMesh)
		return;

	physx::PxConvexMesh* previousConvexMesh = m_convexMesh;

	m_convexMesh = convexMesh;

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

	if (previousConvexMesh)
		previousConvexMesh->release();
}

bool OvPhysics::Entities::PhysicalConvex::HasMesh() const
{
	return m_convexMesh != nullptr;
}

std::vector<OvMaths::FVector3> OvPhysics::Entities::PhysicalConvex::GetHullTriangles() const
{
	std::vector<OvMaths::FVector3> triangles;

	if (!m_convexMesh)
		return triangles;

	const physx::PxVec3* vertices = m_convexMesh->getVertices();
	const physx::PxU8* indices = m_convexMesh->getIndexBuffer();
	const physx::PxU32 polygonCount = m_convexMesh->getNbPolygons();

	physx::PxHullPolygon polygon;

	for (physx::PxU32 i = 0; i < polygonCount; ++i)
	{
		if (!m_convexMesh->getPolygonData(i, polygon))
			continue;

		/* The polygons of a convex hull are convex, a triangle fan is enough to draw them */
		for (physx::PxU32 j = 1; j + 1 < polygon.mNbVerts; ++j)
		{
			triangles.push_back(Conversion::ToOvVector3(vertices[indices[polygon.mIndexBase]]));
			triangles.push_back(Conversion::ToOvVector3(vertices[indices[polygon.mIndexBase + j]]));
			triangles.push_back(Conversion::ToOvVector3(vertices[indices[polygon.mIndexBase + j + 1]]));
		}
	}

	return triangles;
}

void OvPhysics::Entities::PhysicalConvex::AttachShape()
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

void OvPhysics::Entities::PhysicalConvex::CreateShape()
{
	/* No geometry yet: the shape will be created by AttachShape once a mesh is cooked */
	if (!m_convexMesh)
		return;

	m_shape = s_physics->createShape(physx::PxConvexMeshGeometry(m_convexMesh), *m_material, true);
}

void OvPhysics::Entities::PhysicalConvex::UpdateShapeGeometry()
{
	if (!m_shape || !m_convexMesh)
		return;

	m_shape->setGeometry(physx::PxConvexMeshGeometry
	(
		m_convexMesh,
		physx::PxMeshScale(Conversion::ToPxVector3(m_scale), physx::PxQuat(physx::PxIdentity))
	));
}
