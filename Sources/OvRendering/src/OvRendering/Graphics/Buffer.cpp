/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstring>

#include <OvDebug/Assertion.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/Buffer.h>
#include <OvRendering/Utils/Conversions.h>

namespace OvRendering::Graphics
{
	Buffer::Buffer() = default;

	Buffer::~Buffer()
	{
		if (m_bindIndex.has_value())
		{
			if (auto* driver = Context::Driver::GetInstance())
			{
				const VkDescriptorType type = (*m_boundAs == Types::EBufferType::SHADER_STORAGE) ?
					VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
				driver->UnregisterGlobalBuffer(*m_bindIndex, this);
				(void)type;
			}
		}
		Destroy();
	}

	void Buffer::Destroy()
	{
		auto* driver = Context::Driver::GetInstance();
		if (!driver)
			return;

		if (m_buffer != VK_NULL_HANDLE)
		{
			if (m_memory != VK_NULL_HANDLE)
				vkUnmapMemory(driver->GetVkDevice(), m_memory);
			vkDestroyBuffer(driver->GetVkDevice(), m_buffer, nullptr);
			m_buffer = VK_NULL_HANDLE;
		}
		if (m_memory != VK_NULL_HANDLE)
		{
			vkFreeMemory(driver->GetVkDevice(), m_memory, nullptr);
			m_memory = VK_NULL_HANDLE;
		}
		m_mapped = nullptr;
		m_allocatedBytes = 0;
	}

	uint64_t Buffer::Allocate(uint64_t p_size, Types::EAccessSpecifier p_usage)
	{
		Destroy();

		if (p_size == 0)
			return 0;

		auto* driver = Context::Driver::GetInstance();
		OVASSERT(driver != nullptr, "Graphics::Buffer used without a driver");

		driver->CreateHostVisibleBuffer(p_size, Utils::ToVkBufferUsage(p_usage),
			m_buffer, m_memory, m_mapped);
		m_allocatedBytes = p_size;

		// Re-register in the global descriptor set if this buffer was bound
		if (m_bindIndex.has_value() && m_boundAs.has_value() &&
			(*m_boundAs == Types::EBufferType::UNIFORM || *m_boundAs == Types::EBufferType::SHADER_STORAGE))
		{
			const VkDescriptorType type = (*m_boundAs == Types::EBufferType::SHADER_STORAGE) ?
				VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			driver->RegisterGlobalBuffer(*m_bindIndex, type, this);
		}

		return m_allocatedBytes;
	}

	void Buffer::Upload(const void* p_data, std::optional<Data::BufferMemoryRange> p_range)
	{
		if (!m_mapped || !p_data)
			return;

		const uint64_t offset = p_range ? p_range->offset : 0;
		const uint64_t size = p_range ? p_range->size : m_allocatedBytes;

		if (offset + size > m_allocatedBytes)
			return;

		std::memcpy(static_cast<char*>(m_mapped) + offset, p_data, static_cast<size_t>(size));
	}

	bool Buffer::IsValid() const
	{
		return m_buffer != VK_NULL_HANDLE;
	}

	bool Buffer::IsEmpty() const
	{
		return m_allocatedBytes == 0;
	}

	uint64_t Buffer::GetSize() const
	{
		return m_allocatedBytes;
	}

	void Buffer::Bind(Types::EBufferType p_type, std::optional<uint32_t> p_index)
	{
		// Vertex/index buffers are bound per-draw by the driver (no global state in Vulkan)
		m_boundAs = p_type;

		if (p_index.has_value() &&
			(p_type == Types::EBufferType::UNIFORM || p_type == Types::EBufferType::SHADER_STORAGE))
		{
			if (m_bindIndex.has_value() && *m_bindIndex != *p_index)
				Unbind();

			m_bindIndex = p_index;

			if (auto* driver = Context::Driver::GetInstance())
			{
				const VkDescriptorType type = (p_type == Types::EBufferType::SHADER_STORAGE) ?
					VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
				driver->RegisterGlobalBuffer(*p_index, type, this);
			}
		}
	}

	void Buffer::Unbind()
	{
		if (m_bindIndex.has_value())
		{
			if (auto* driver = Context::Driver::GetInstance())
				driver->UnregisterGlobalBuffer(*m_bindIndex, this);
			m_bindIndex.reset();
		}
		m_boundAs.reset();
	}

	VkBuffer Buffer::GetVkBuffer() const
	{
		return m_buffer;
	}
}
