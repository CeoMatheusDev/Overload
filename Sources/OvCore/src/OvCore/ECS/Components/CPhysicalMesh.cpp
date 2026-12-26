/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/CPhysicalMesh.h>

#include <OvPhysics/Entities/PhysicalMesh.h>

using namespace OvPhysics::Entities;

OvCore::ECS::Components::CPhysicalMesh::CPhysicalMesh(ECS::Actor& p_owner) : CPhysicalMeshCollider(p_owner)
{
	m_physicalObject = std::make_unique<OvPhysics::Entities::PhysicalMesh>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string OvCore::ECS::Components::CPhysicalMesh::GetName()
{
	return "Physical Mesh";
}

std::string OvCore::ECS::Components::CPhysicalMesh::GetTypeName()
{
	return std::string{ ComponentTraits<CPhysicalMesh>::Name };
}

void OvCore::ECS::Components::CPhysicalMesh::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	CPhysicalMeshCollider::OnInspector(p_root);

	Helpers::GUIDrawer::DrawReadOnlyString(p_root, "Simulation", []()
	{
		return std::string{ "Static (Triangle meshes cannot be dynamic)" };
	});
}

void OvCore::ECS::Components::CPhysicalMesh::ApplyGeometry(const Utils::MeshGeometry& p_geometry)
{
	GetPhysicalObjectAs<PhysicalMesh>().SetMesh(p_geometry.positions, p_geometry.indices);
}

bool OvCore::ECS::Components::CPhysicalMesh::HasCookedGeometry() const
{
	return GetPhysicalObjectAs<PhysicalMesh>().HasMesh();
}
