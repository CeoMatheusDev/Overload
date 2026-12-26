/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

#include <OvRendering/Types/EInternalFormat.h>

namespace OvRendering::Graphics
{
	/**
	* Represents a renderbuffer, used to store render data for the graphics context to use.
	* @note Vulkan-backed image used as a depth/stencil attachment (the
	* replacement for the former Graphics::Renderbuffer, OpenGL).
	*/
	class Renderbuffer final
	{
	public:
		Renderbuffer();
		~Renderbuffer();

		Renderbuffer(const Renderbuffer&) = delete;
		Renderbuffer& operator=(const Renderbuffer&) = delete;
		Renderbuffer(Renderbuffer&&) = delete;
		Renderbuffer& operator=(Renderbuffer&&) = delete;

		/**
		* Uploads the buffer configuration to the GPU
		* @param p_width
		* @param p_height
		* @param p_format
		*/
		void Allocate(uint32_t p_width, uint32_t p_height, Types::EInternalFormat p_format);

		/**
		* Returns true if the render buffer has been properly allocated
		*/
		bool IsValid() const;

		/**
		* Resizes the render buffer
		* @param p_width
		* @param p_height
		*/
		void Resize(uint32_t p_width, uint32_t p_height);

		/**
		* Returns the width of the renderbuffer
		*/
		uint32_t GetWidth() const;

		/**
		* Returns the height of the renderbuffer
		*/
		uint32_t GetHeight() const;

		VkImage GetVkImage() const;
		VkImageView GetVkImageView() const;
		VkFormat GetVkFormat() const;
		uint32_t GetAspectMask() const;

	private:
		void Destroy();

	private:
		uint32_t m_width = 0;
		uint32_t m_height = 0;
		Types::EInternalFormat m_format = Types::EInternalFormat::DEPTH24_STENCIL8;
		VkFormat m_vkFormat = VK_FORMAT_D24_UNORM_S8_UINT;
		VkImage m_image = VK_NULL_HANDLE;
		VkDeviceMemory m_memory = VK_NULL_HANDLE;
		VkImageView m_imageView = VK_NULL_HANDLE;
		bool m_allocated = false;
	};
}
