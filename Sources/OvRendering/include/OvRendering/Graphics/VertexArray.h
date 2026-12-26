/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <initializer_list>
#include <span>
#include <variant>
#include <utility>
#include <vector>

#include <OvRendering/Graphics/Buffer.h>
#include <OvRendering/Types/EAccessSpecifier.h>
#include <OvRendering/Types/EBufferType.h>

namespace OvRendering::Graphics
{
	/**
	* Represents a vertex array object, used to store the state of vertex buffers.
	* @note Vulkan has no VAO concept: this class simply owns the vertex and
	* index buffers of a mesh. The vertex input layout is derived from the
	* bound buffers at pipeline creation time (see OvRendering::Context::Driver).
	*/
	/**
	* Float vertex attribute description (components of 4 bytes)
	*/
	struct FloatVertexAttribute
	{
		uint32_t componentCount = 3;
	};

	/**
	* Integer vertex attribute description (components of 4 bytes)
	*/
	struct IntegerVertexAttribute
	{
		uint32_t componentCount = 4;
	};

	using VertexAttribute = std::variant<FloatVertexAttribute, IntegerVertexAttribute>;

	class VertexArray final
	{
	public:
		/**
		* Creates a vertex array
		*/
		VertexArray();

		/**
		* Destroys the vertex array
		*/
		~VertexArray();

		VertexArray(const VertexArray&) = delete;
		VertexArray& operator=(const VertexArray&) = delete;
		VertexArray(VertexArray&&) = delete;
		VertexArray& operator=(VertexArray&&) = delete;

		/**
		* Defines the vertex layout from attribute descriptions, a vertex buffer and an index buffer.
		* Attributes receive locations 0..n-1 on binding 0, in declaration order.
		* @param p_attributes
		* @param p_vertexBuffer
		* @param p_indexBuffer
		*/
		void SetLayout(
			std::initializer_list<VertexAttribute> p_attributes,
			Buffer& p_vertexBuffer,
			Buffer& p_indexBuffer
		);

		/**
		* Binds a buffer to the vertex array
		* @param p_buffer
		* @param p_type
		* @param p_index
		* @param p_stride
		* @param p_offset
		* @param p_divisor
		* @note divisor == 0: per-vertex attribute; divisor > 0: instanced
		*/
		void BindBuffer(
			Buffer& p_buffer,
			Types::EBufferType p_type,
			uint32_t p_index,
			uint32_t p_stride,
			uint32_t p_offset,
			uint32_t p_divisor = 0
		);

		/**
		* Stores the number of indices used by the vertex array
		* @param p_count
		*/
		void SetIndexCount(uint32_t p_count);

		/**
		* Returns the number of indices used by the vertex array
		*/
		uint32_t GetIndexCount() const;

		/**
		* Uploads data to the buffers of the vertex array
		* @param p_data
		* @param p_size
		* @param p_bufferIndex
		*/
		void UploadData(const void* p_data, uint64_t p_size, uint32_t p_bufferIndex) const;

		/**
		* Returns the buffer bound at the given index
		*/
		Buffer* GetBuffer(uint32_t p_index) const;

		/**
		* Returns all bound buffers
		*/
		const std::vector<Buffer*>& GetBuffers() const;

		/**
		* Returns the index buffer, if any
		*/
		Buffer* GetIndexBuffer() const;

		/* ------ Helpers used by the driver when creating pipelines ------ */

		/**
		* Attribute description gathered from BindBuffer calls
		*/
		struct AttributeDesc
		{
			uint32_t location = 0;
			uint32_t binding = 0;
			VkFormat format = VK_FORMAT_R32G32B32_SFLOAT;
			uint32_t byteSize = 12;
			uint32_t offset = 0;
			uint32_t stride = 0;
			uint32_t divisor = 0;
		};

		const std::vector<AttributeDesc>& GetAttributes() const;
		uint32_t GetVertexCount() const;

		VkBuffer GetVkVertexBuffer(uint32_t p_binding) const;
		VkDeviceSize GetVkVertexOffset(uint32_t p_binding) const;

	private:
		struct BoundBuffer
		{
			Buffer* buffer = nullptr;
			Types::EBufferType type = Types::EBufferType::VERTEX;
			uint32_t index = 0;
			uint32_t stride = 0;
			uint32_t offset = 0;
			uint32_t divisor = 0;
		};

		std::vector<BoundBuffer> m_vertexBuffers;
		Buffer* m_indexBuffer = nullptr;
		std::vector<AttributeDesc> m_attributes;
		uint32_t m_indexCount = 0;
		uint32_t m_vertexCount = 0;
	};
}
