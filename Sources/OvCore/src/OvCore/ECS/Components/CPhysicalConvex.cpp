/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalConvex.h>

#include <OvPhysics/Entities/PhysicalConvex.h>

using namespace OvPhysics::Entities;

OvCore::ECS::Components::CPhysicalConvex::CPhysicalConvex(ECS::Actor& p_owner) : CPhysicalMeshCollider(p_owner)
{
	m_physicalObject = std::make_unique<OvPhysics::Entities::PhysicalConvex>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string OvCore::ECS::Components::CPhysicalConvex::GetName()
{
	return "Physical Convex";
}

std::string OvCore::ECS::Components::CPhysicalConvex::GetTypeName()
{
	return std::string{ ComponentTraits<CPhysicalConvex>::Name };
}

void OvCore::ECS::Components::CPhysicalConvex::ApplyGeometry(const Utils::MeshGeometry& p_geometry)
{
	GetPhysicalObjectAs<PhysicalConvex>().SetVertices(p_geometry.positions);
}

void OvCore::ECS::Components::CPhysicalConvex::BuildWireframe(const Utils::MeshGeometry& p_geometry)
{
	auto hullTriangles = GetPhysicalObjectAs<PhysicalConvex>().GetHullTriangles();

	if (hullTriangles.empty())
	{
		CPhysicalMeshCollider::BuildWireframe(p_geometry);
		return;
	}

	m_wireframeVertices = std::move(hullTriangles);
	m_triangleCount = static_cast<std::uint32_t>(m_wireframeVertices.size() / 3);

	UpdateBoundingRadius();
}

bool OvCore::ECS::Components::CPhysicalConvex::HasCookedGeometry() const
{
	return GetPhysicalObjectAs<PhysicalConvex>().HasMesh();
}
