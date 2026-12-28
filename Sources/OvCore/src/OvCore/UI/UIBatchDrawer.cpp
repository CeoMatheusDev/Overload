/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvCore/UI/UIBatchDrawer.h"

namespace
{
	// Layout of UIVertex: float x, y; float u, v; uint32 color (RGBA8, normalized)
	constexpr uint32_t kUIVertexStride = 20;
}

OvCore::UI::UIBatchDrawer::UIBatchDrawer() :
	m_mesh({
		baregl::data::FloatVertexAttribute{ baregl::types::EDataType::FLOAT, 2 },          // position (NDC)
		baregl::data::FloatVertexAttribute{ baregl::types::EDataType::FLOAT, 2 },          // uv
		baregl::data::FloatVertexAttribute{ baregl::types::EDataType::UNSIGNED_BYTE, 4, true } // color
	}, kUIVertexStride)
{
}

OvRendering::Resources::DynamicMesh& OvCore::UI::UIBatchDrawer::GetMesh()
{
	return m_mesh;
}

void OvCore::UI::UIBatchDrawer::BuildIndices(uint32_t p_quadCount)
{
	// clear() keeps the capacity, so only the first frame (or a larger one) allocates
	m_indices.clear();
	m_indices.reserve(static_cast<size_t>(p_quadCount) * 6);

	for (uint32_t quad = 0; quad < p_quadCount; ++quad)
	{
		const uint32_t base = quad * 4;
		m_indices.push_back(base + 0);
		m_indices.push_back(base + 1);
		m_indices.push_back(base + 2);
		m_indices.push_back(base + 2);
		m_indices.push_back(base + 3);
		m_indices.push_back(base + 0);
	}
}
