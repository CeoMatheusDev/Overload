/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvRendering/Resources/Mesh.h>
#include <OvRendering/Resources/Model.h>
#include <OvCore/Utils/MeshGeometry.h>

bool OvCore::Utils::MeshGeometry::IsEmpty() const
{
	return positions.empty() || indices.size() < 3;
}

std::uint32_t OvCore::Utils::MeshGeometry::GetTriangleCount() const
{
	return static_cast<std::uint32_t>(indices.size() / 3);
}

void OvCore::Utils::MeshGeometry::Append(const OvRendering::Resources::Mesh& p_mesh)
{
	const auto& meshPositions = p_mesh.GetPositions();
	const auto& meshIndices = p_mesh.GetIndices();

	const std::uint32_t offset = static_cast<std::uint32_t>(positions.size());

	positions.insert(positions.end(), meshPositions.begin(), meshPositions.end());

	for (const auto index : meshIndices)
		indices.push_back(index + offset);
}

OvCore::Utils::MeshGeometry OvCore::Utils::MeshGeometry::FromModel(const OvRendering::Resources::Model& p_model, int p_meshIndex)
{
	MeshGeometry geometry;

	const auto& meshes = p_model.GetMeshes();

	for (std::size_t i = 0; i < meshes.size(); ++i)
	{
		if (p_meshIndex >= 0 && static_cast<std::size_t>(p_meshIndex) != i)
			continue;

		if (const auto* mesh = meshes[i])
			geometry.Append(*mesh);
	}

	return geometry;
}
