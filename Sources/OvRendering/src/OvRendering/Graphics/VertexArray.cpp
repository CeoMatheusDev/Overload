/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include <OvRendering/Graphics/VertexArray.h>

namespace OvRendering::Graphics
{
	namespace
	{
		VkFormat FloatFormat(uint32_t p_components)
		{
			switch (p_components)
			{
			case 1: return VK_FORMAT_R32_SFLOAT;
			case 2: return VK_FORMAT_R32G32_SFLOAT;
			case 3: return VK_FORMAT_R32G32B32_SFLOAT;
			default: return VK_FORMAT_R32G32B32A32_SFLOAT;
			}
		}

		VkFormat UIntFormat(uint32_t p_components)
		{
			switch (p_components)
			{
			case 1: return VK_FORMAT_R32_UINT;
			case 2: return VK_FORMAT_R32G32_UINT;
			case 3: return VK_FORMAT_R32G32B32_UINT;
			default: return VK_FORMAT_R32G32B32A32_UINT;
			}
		}
	}

	VertexArray::VertexArray() = default;

	VertexArray::~VertexArray() = default;

	void VertexArray::SetLayout(
		std::initializer_list<VertexAttribute> p_attributes,
		Buffer& p_vertexBuffer,
		Buffer& p_indexBuffer
	)
	{
		m_attributes.clear();
		m_indexBuffer = &p_indexBuffer;
		m_vertexBuffers.clear();
		m_vertexBuffers.push_back(BoundBuffer{
			.buffer = &p_vertexBuffer,
			.type = Types::EBufferType::VERTEX,
			.index = 0,
			.stride = 0,
			.offset = 0,
			.divisor = 0
		});

		uint32_t offset = 0;
		uint32_t stride = 0;
		uint32_t i = 0;
		for (const auto& attribute : p_attributes)
		{
			const bool isFloat = std::holds_alternative<FloatVertexAttribute>(attribute);
			const uint32_t components = isFloat ?
				std::get<FloatVertexAttribute>(attribute).componentCount :
				std::get<IntegerVertexAttribute>(attribute).componentCount;

			AttributeDesc desc{};
			desc.location = i;
			desc.binding = 0;
			desc.format = isFloat ? FloatFormat(components) : UIntFormat(components);
			desc.byteSize = components * 4;
			desc.offset = offset;
			desc.divisor = 0;

			m_attributes.push_back(desc);
			offset += desc.byteSize;
			stride += desc.byteSize;
			++i;
		}

		for (auto& attr : m_attributes)
			attr.stride = stride;
		m_vertexBuffers[0].stride = stride;

		// Vertex count derived from the vertex buffer size
		m_vertexCount = stride > 0 ?
			static_cast<uint32_t>(p_vertexBuffer.GetSize() / stride) : 0;
	}

	void VertexArray::BindBuffer(
		Buffer& p_buffer,
		Types::EBufferType p_type,
		uint32_t p_index,
		uint32_t p_stride,
		uint32_t p_offset,
		uint32_t p_divisor
	)
	{
		if (p_type == Types::EBufferType::INDEX)
		{
			m_indexBuffer = &p_buffer;
			return;
		}

		m_vertexBuffers.push_back(BoundBuffer{
			.buffer = &p_buffer,
			.type = p_type,
			.index = p_index,
			.stride = p_stride,
			.offset = p_offset,
			.divisor = p_divisor
		});

		// Single vec3 float attribute fallback for direct BindBuffer usage
		AttributeDesc desc{};
		desc.location = p_index;
		desc.binding = p_index;
		desc.format = VK_FORMAT_R32G32B32_SFLOAT;
		desc.byteSize = 12;
		desc.offset = p_offset;
		desc.stride = p_stride > 0 ? p_stride : 12;
		desc.divisor = p_divisor;
		m_attributes.push_back(desc);

		if (p_stride > 0)
			m_vertexCount = static_cast<uint32_t>(p_buffer.GetSize() / p_stride);
	}

	void VertexArray::SetIndexCount(uint32_t p_count)
	{
		m_indexCount = p_count;
	}

	uint32_t VertexArray::GetIndexCount() const
	{
		return m_indexCount;
	}

	void VertexArray::UploadData(const void* p_data, uint64_t p_size, uint32_t p_bufferIndex) const
	{
		if (auto* buffer = GetBuffer(p_bufferIndex))
			buffer->Upload(p_data, Data::BufferMemoryRange{ 0, p_size });
	}

	Buffer* VertexArray::GetBuffer(uint32_t p_index) const
	{
		for (const auto& bound : m_vertexBuffers)
		{
			if (bound.index == p_index)
				return bound.buffer;
		}
		if (p_index == 0 && m_indexBuffer)
			return m_indexBuffer;
		return nullptr;
	}

	const std::vector<Buffer*>& VertexArray::GetBuffers() const
	{
		// Materialized on the fly is not possible (const ref return):
		// callers should use GetBuffer()/GetIndexBuffer(). Keep a stable empty on misuse.
		static const std::vector<Buffer*> kEmpty;
		return kEmpty;
	}

	Buffer* VertexArray::GetIndexBuffer() const
	{
		return m_indexBuffer;
	}

	const std::vector<VertexArray::AttributeDesc>& VertexArray::GetAttributes() const
	{
		return m_attributes;
	}

	uint32_t VertexArray::GetVertexCount() const
	{
		return m_vertexCount;
	}

	VkBuffer VertexArray::GetVkVertexBuffer(uint32_t p_binding) const
	{
		for (const auto& bound : m_vertexBuffers)
		{
			if (bound.index == p_binding && bound.buffer)
				return bound.buffer->GetVkBuffer();
		}
		return VK_NULL_HANDLE;
	}

	VkDeviceSize VertexArray::GetVkVertexOffset(uint32_t p_binding) const
	{
		for (const auto& bound : m_vertexBuffers)
		{
			if (bound.index == p_binding)
				return bound.offset;
		}
		return 0;
	}
}
