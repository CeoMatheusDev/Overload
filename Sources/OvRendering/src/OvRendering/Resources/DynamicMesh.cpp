/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvRendering/Resources/DynamicMesh.h>

#include <algorithm>

namespace
{
	// Capacity grows geometrically so that a steadily increasing frame size reallocates only a few times
	uint64_t GrowCapacity(uint64_t p_current, uint64_t p_required)
	{
		uint64_t capacity = std::max<uint64_t>(p_current, 1024);
		while (capacity < p_required) capacity *= 2;
		return capacity;
	}
}

OvRendering::Resources::DynamicMesh::DynamicMesh(baregl::data::VertexAttributeLayout p_layout, uint32_t p_vertexStride) :
	m_vertexStride(p_vertexStride)
{
	// The layout is only read during this call; the initializer_list backing store outlives it
	m_vertexArray.SetLayout(p_layout, m_vertexBuffer, m_indexBuffer);
}

void OvRendering::Resources::DynamicMesh::Upload(const void* p_vertices, uint32_t p_vertexCount, const uint32_t* p_indices, uint32_t p_indexCount)
{
	m_vertexCount = p_vertexCount;
	m_indexCount = p_indexCount;

	if (p_vertexCount == 0 || p_indexCount == 0)
	{
		return;
	}

	// Capacity is kept in bytes so that Allocate is called only when the frame outgrows the buffer
	const uint64_t vertexBytes = static_cast<uint64_t>(p_vertexCount) * m_vertexStride;
	const uint64_t indexBytes = static_cast<uint64_t>(p_indexCount) * sizeof(uint32_t);

	if (vertexBytes > m_vertexCapacityBytes)
	{
		m_vertexCapacityBytes = GrowCapacity(m_vertexCapacityBytes, vertexBytes);
		m_vertexBuffer.Allocate(m_vertexCapacityBytes, baregl::types::EAccessSpecifier::DYNAMIC_DRAW);
	}

	if (indexBytes > m_indexCapacityBytes)
	{
		m_indexCapacityBytes = GrowCapacity(m_indexCapacityBytes, indexBytes);
		m_indexBuffer.Allocate(m_indexCapacityBytes, baregl::types::EAccessSpecifier::DYNAMIC_DRAW);
	}

	m_vertexBuffer.Upload(p_vertices, baregl::data::BufferMemoryRange{ 0, vertexBytes });
	m_indexBuffer.Upload(p_indices, baregl::data::BufferMemoryRange{ 0, indexBytes });
}

void OvRendering::Resources::DynamicMesh::Bind() const
{
	m_vertexArray.Bind();
}

void OvRendering::Resources::DynamicMesh::Unbind() const
{
	m_vertexArray.Unbind();
}

uint32_t OvRendering::Resources::DynamicMesh::GetVertexCount() const
{
	return m_vertexCount;
}

uint32_t OvRendering::Resources::DynamicMesh::GetIndexCount() const
{
	return m_indexCount;
}

const OvRendering::Geometry::BoundingSphere& OvRendering::Resources::DynamicMesh::GetBoundingSphere() const
{
	return m_boundingSphere;
}
