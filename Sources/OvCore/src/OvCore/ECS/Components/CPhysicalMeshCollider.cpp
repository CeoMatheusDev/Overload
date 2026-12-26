/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <OvCore/ECS/Actor.h>
#include <OvCore/Helpers/Serializer.h>
#include <OvCore/Helpers/GUIDrawer.h>
#include <OvCore/ECS/Components/CModelRenderer.h>
#include <OvCore/ECS/Components/CPhysicalMeshCollider.h>

#include <OvUI/Widgets/Selection/ComboBox.h>

#include <OvRendering/Resources/Model.h>

using namespace OvCore::Helpers;
using namespace OvRendering::Resources;

OvCore::ECS::Components::CPhysicalMeshCollider::CPhysicalMeshCollider(ECS::Actor& p_owner) : CPhysicalObject(p_owner)
{
}

int OvCore::ECS::Components::CPhysicalMeshCollider::GetMeshIndex() const
{
	return m_meshIndex;
}

void OvCore::ECS::Components::CPhysicalMeshCollider::SetMeshIndex(int p_meshIndex)
{
	const int clampedIndex = std::max(p_meshIndex, -1);

	if (m_meshIndex != clampedIndex)
	{
		m_meshIndex = clampedIndex;
		UpdateCollisionMesh();
	}
}

Model* OvCore::ECS::Components::CPhysicalMeshCollider::GetSourceModel() const
{
	if (auto modelRenderer = owner.GetComponent<CModelRenderer>())
		return modelRenderer->GetModel();

	return nullptr;
}

bool OvCore::ECS::Components::CPhysicalMeshCollider::HasCollisionMesh() const
{
	return m_cooked && HasCookedGeometry();
}

std::uint32_t OvCore::ECS::Components::CPhysicalMeshCollider::GetTriangleCount() const
{
	return m_triangleCount;
}

float OvCore::ECS::Components::CPhysicalMeshCollider::GetBoundingRadius() const
{
	return m_boundingRadius;
}

const std::vector<OvMaths::FVector3>& OvCore::ECS::Components::CPhysicalMeshCollider::GetWireframeVertices() const
{
	return m_wireframeVertices;
}

bool OvCore::ECS::Components::CPhysicalMeshCollider::UpdateCollisionMesh(bool p_force)
{
	Model* model = GetSourceModel();

	if (!model)
	{
		ResetCachedGeometry();
		return false;
	}

	const bool upToDate = m_cooked && !p_force && m_sourceModel == model && m_cookedMeshIndex == m_meshIndex;

	if (upToDate)
		return HasCookedGeometry();

	Utils::MeshGeometry geometry = Utils::MeshGeometry::FromModel(*model, m_meshIndex);

	if (geometry.IsEmpty())
	{
		ResetCachedGeometry();
		return false;
	}

	ApplyGeometry(geometry);

	m_sourceModel = model;
	m_cookedMeshIndex = m_meshIndex;
	m_cooked = true;
	BuildWireframe(geometry);

	return HasCookedGeometry();
}

void OvCore::ECS::Components::CPhysicalMeshCollider::BuildWireframe(const Utils::MeshGeometry& p_geometry)
{
	/* The triangle list used to draw the wireframe of the collider */
	m_wireframeVertices.clear();
	m_wireframeVertices.reserve(p_geometry.indices.size());

	for (const auto index : p_geometry.indices)
		m_wireframeVertices.push_back(p_geometry.positions[index]);

	m_triangleCount = p_geometry.GetTriangleCount();

	UpdateBoundingRadius();
}

void OvCore::ECS::Components::CPhysicalMeshCollider::UpdateBoundingRadius()
{
	m_boundingRadius = 0.0f;

	for (const auto& position : m_wireframeVertices)
	{
		const float squaredLength = position.x * position.x + position.y * position.y + position.z * position.z;
		m_boundingRadius = std::max(m_boundingRadius, std::sqrt(squaredLength));
	}
}

void OvCore::ECS::Components::CPhysicalMeshCollider::ResetCachedGeometry()
{
	m_sourceModel = nullptr;
	m_cooked = false;
	m_cookedMeshIndex = m_meshIndex;
	m_triangleCount = 0;
	m_boundingRadius = 0.0f;
	m_wireframeVertices.clear();
}

void OvCore::ECS::Components::CPhysicalMeshCollider::OnAwake()
{
	UpdateCollisionMesh();
}

void OvCore::ECS::Components::CPhysicalMeshCollider::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	CPhysicalObject::OnSerialize(p_doc, p_node);

	Serializer::SerializeInt(p_doc, p_node, "mesh_index", m_meshIndex);
}

void OvCore::ECS::Components::CPhysicalMeshCollider::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	CPhysicalObject::OnDeserialize(p_doc, p_node);

	int meshIndex = -1;
	Serializer::DeserializeInt(p_doc, p_node, "mesh_index", meshIndex);

	SetMeshIndex(meshIndex);
}

void OvCore::ECS::Components::CPhysicalMeshCollider::OnInspector(OvUI::Internal::WidgetContainer& p_root)
{
	CPhysicalObject::OnInspector(p_root);

	DrawMeshSelection(p_root);

	GUIDrawer::DrawReadOnlyString(p_root, "Triangles", [this]()
	{
		if (!HasCollisionMesh())
			return std::string{ "No collision mesh" };

		return std::to_string(GetTriangleCount());
	});
}

void OvCore::ECS::Components::CPhysicalMeshCollider::DrawMeshSelection(OvUI::Internal::WidgetContainer& p_root)
{
	GUIDrawer::CreateTitle(p_root, "Source Mesh");

	Model* model = GetSourceModel();

	if (!model)
	{
		GUIDrawer::DrawReadOnlyString(p_root, "Mesh", []() { return std::string{ "No model renderer" }; });
		return;
	}

	auto& meshComboBox = p_root.CreateWidget<OvUI::Widgets::Selection::ComboBox>(m_meshIndex + 1);

	meshComboBox.choices.emplace(0, "All meshes");

	const auto& meshes = model->GetMeshes();

	for (std::size_t i = 0; i < meshes.size(); ++i)
		meshComboBox.choices.emplace(static_cast<int>(i) + 1, "Mesh " + std::to_string(i));

	meshComboBox.ValueChangedEvent += [this](int p_choice)
	{
		SetMeshIndex(p_choice - 1);
	};
}
