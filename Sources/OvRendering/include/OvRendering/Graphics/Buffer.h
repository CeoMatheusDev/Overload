/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>

#include <OvRendering/Data/BufferMemoryRange.h>
#include <OvRendering/Types/EAccessSpecifier.h>
#include <OvRendering/Types/EBufferType.h>

namespace OvRendering::Graphics
{
	/**
	* Represents a buffer, used to store data on the GPU.
	* @note Vulkan-backed replacement for the former Graphics::Buffer (OpenGL).
	* Buffers are host-visible and host-coherent: Upload() is a memcpy into
	* mapped memory, safe because the driver synchronizes frames (see
	* OvRendering::Context::Driver::OnFrameCompleted).
	* Binding a buffer as UNIFORM/SHADER_STORAGE with an index registers it
	* in the driver's global descriptor set (set = 1).
	*/
	class Buffer final
	{
	public:
		/**
		* Creates a buffer
		*/
		Buffer();

		/**
		* Destroys the buffer
		*/
		~Buffer();

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;
		Buffer(Buffer&&) = delete;
		Buffer& operator=(Buffer&&) = delete;

		/**
		* Allocates memory for the buffer (re-allocates if already allocated)
		* @param p_size
		* @param p_usage
		* @return The size of the allocated memory in bytes
		*/
		uint64_t Allocate(uint64_t p_size, Types::EAccessSpecifier p_usage = Types::EAccessSpecifier::STATIC_DRAW);

		/**
		* Uploads data to the buffer
		* @param p_data
		* @param p_range
		*/
		void Upload(const void* p_data, std::optional<Data::BufferMemoryRange> p_range = std::nullopt);

		/**
		* Returns true if the buffer is valid (properly allocated)
		*/
		bool IsValid() const;

		/**
		* Returns true if the buffer is empty
		*/
		bool IsEmpty() const;

		/**
		* Returns the size of the allocated buffer in bytes
		*/
		uint64_t GetSize() const;

		/**
		* Binds the buffer as a global shader resource
		* @param p_type Type of the buffer to bind
		* @param p_index (Optional) Global descriptor binding to register the buffer at.
		* Resources like the engine UBO (binding 0), lights SSBO (binding 8) and
		* skinning SSBO (binding 9) use this. Vertex/index buffers don't need it.
		*/
		void Bind(
			Types::EBufferType p_type,
			std::optional<uint32_t> p_index = std::nullopt
		);

		/**
		* Unbinds the buffer (clears its global descriptor binding, if any)
		*/
		void Unbind();

		/**
		* Returns the Vulkan buffer handle
		*/
		VkBuffer GetVkBuffer() const;

	private:
		void Destroy();

	private:
		VkBuffer m_buffer = VK_NULL_HANDLE;
		VkDeviceMemory m_memory = VK_NULL_HANDLE;
		void* m_mapped = nullptr;
		uint64_t m_allocatedBytes = 0;
		std::optional<Types::EBufferType> m_boundAs = std::nullopt;
		std::optional<uint32_t> m_bindIndex = std::nullopt;
	};
}
