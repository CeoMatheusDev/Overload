/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvDebug/Assertion.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/Renderbuffer.h>
#include <OvRendering/Utils/Conversions.h>

namespace OvRendering::Graphics
{
	Renderbuffer::Renderbuffer() = default;

	Renderbuffer::~Renderbuffer()
	{
		Destroy();
	}

	void Renderbuffer::Destroy()
	{
		auto* driver = Context::Driver::GetInstance();
		if (!driver || driver->GetVkDevice() == VK_NULL_HANDLE)
			return;

		if (m_imageView != VK_NULL_HANDLE)
			vkDestroyImageView(driver->GetVkDevice(), m_imageView, nullptr);
		if (m_image != VK_NULL_HANDLE)
			vkDestroyImage(driver->GetVkDevice(), m_image, nullptr);
		if (m_memory != VK_NULL_HANDLE)
			vkFreeMemory(driver->GetVkDevice(), m_memory, nullptr);

		m_imageView = VK_NULL_HANDLE;
		m_image = VK_NULL_HANDLE;
		m_memory = VK_NULL_HANDLE;
		m_allocated = false;
	}

	void Renderbuffer::Allocate(uint32_t p_width, uint32_t p_height, Types::EInternalFormat p_format)
	{
		Destroy();

		m_width = p_width;
		m_height = p_height;
		m_format = p_format;
		m_vkFormat = Utils::ToVkFormat(p_format);

		auto* driver = Context::Driver::GetInstance();
		OVASSERT(driver != nullptr, "Graphics::Renderbuffer used without a driver");
		const auto device = driver->GetVkDevice();

		VkImageCreateInfo imageInfo{};
		imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		imageInfo.imageType = VK_IMAGE_TYPE_2D;
		imageInfo.format = m_vkFormat;
		imageInfo.extent = { p_width, p_height, 1 };
		imageInfo.mipLevels = 1;
		imageInfo.arrayLayers = 1;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		OVASSERT(vkCreateImage(device, &imageInfo, nullptr, &m_image) == VK_SUCCESS,
			"Failed to create renderbuffer image");

		VkMemoryRequirements memReq{};
		vkGetImageMemoryRequirements(device, m_image, &memReq);

		VkMemoryAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocInfo.allocationSize = memReq.size;
		allocInfo.memoryTypeIndex = driver->FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		OVASSERT(vkAllocateMemory(device, &allocInfo, nullptr, &m_memory) == VK_SUCCESS,
			"Failed to allocate renderbuffer memory");
		vkBindImageMemory(device, m_image, m_memory, 0);

		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = m_image;
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = m_vkFormat;
		viewInfo.subresourceRange.aspectMask = GetAspectMask();
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		OVASSERT(vkCreateImageView(device, &viewInfo, nullptr, &m_imageView) == VK_SUCCESS,
			"Failed to create renderbuffer image view");

		m_allocated = true;
	}

	bool Renderbuffer::IsValid() const
	{
		return m_allocated;
	}

	void Renderbuffer::Resize(uint32_t p_width, uint32_t p_height)
	{
		if (p_width == m_width && p_height == m_height)
			return;
		Allocate(p_width, p_height, m_format);
	}

	uint32_t Renderbuffer::GetWidth() const
	{
		return m_width;
	}

	uint32_t Renderbuffer::GetHeight() const
	{
		return m_height;
	}

	VkImage Renderbuffer::GetVkImage() const
	{
		return m_image;
	}

	VkImageView Renderbuffer::GetVkImageView() const
	{
		return m_imageView;
	}

	VkFormat Renderbuffer::GetVkFormat() const
	{
		return m_vkFormat;
	}

	uint32_t Renderbuffer::GetAspectMask() const
	{
		return Utils::GetFormatAspectMask(m_vkFormat);
	}
}
