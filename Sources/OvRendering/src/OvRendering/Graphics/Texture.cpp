/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <format>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/Texture.h>
#include <OvRendering/Utils/Conversions.h>
#include <OvRendering/Utils/ResourceTracking.h>

namespace OvRendering::Graphics
{
	namespace
	{
		std::atomic<uint32_t> g_nextTextureID{ 1 };

		VkFilter MinFilterToVk(Types::ETextureFilteringMode p_mode, VkSamplerMipmapMode& p_mipmapMode)
		{
			using namespace Types;
			switch (p_mode)
			{
			case ETextureFilteringMode::NEAREST_MIPMAP_NEAREST:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
				return VK_FILTER_NEAREST;
			case ETextureFilteringMode::NEAREST_MIPMAP_LINEAR:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
				return VK_FILTER_NEAREST;
			case ETextureFilteringMode::NEAREST:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
				return VK_FILTER_NEAREST;
			case ETextureFilteringMode::LINEAR_MIPMAP_LINEAR:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
				return VK_FILTER_LINEAR;
			case ETextureFilteringMode::LINEAR_MIPMAP_NEAREST:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
				return VK_FILTER_LINEAR;
			default:
				p_mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
				return VK_FILTER_LINEAR;
			}
		}

		VkImageUsageFlags ComputeUsage(VkFormat p_format, const Data::TextureDesc& p_desc)
		{
			VkImageUsageFlags usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
				VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

			if (p_desc.mutableDesc.has_value())
			{
				usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
				if (Utils::IsDepthFormat(p_format))
					usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
			}

			return usage;
		}
	}

	Texture::Texture(Types::ETextureType p_type, std::string_view p_debugName) :
		m_type(p_type),
		m_debugName(p_debugName),
		m_id(g_nextTextureID.fetch_add(1))
	{
	}

	Texture::~Texture()
	{
		DestroyImage();
	}

	void Texture::DestroyImage()
	{
		if (m_allocated)
			Utils::ResourceTracking::NotifyTextureDestroyed(*this);

		auto* driver = Context::Driver::GetInstance();
		if (!driver || driver->GetVkDevice() == VK_NULL_HANDLE)
			return;

		for (auto& pending : m_pendingStaging)
		{
			if (pending.buffer != VK_NULL_HANDLE)
				vkDestroyBuffer(driver->GetVkDevice(), pending.buffer, nullptr);
			if (pending.memory != VK_NULL_HANDLE)
				vkFreeMemory(driver->GetVkDevice(), pending.memory, nullptr);
		}
		m_pendingStaging.clear();

		for (auto& [key, view] : m_layerViews)
		{
			(void)key;
			if (view != VK_NULL_HANDLE)
				vkDestroyImageView(driver->GetVkDevice(), view, nullptr);
		}
		m_layerViews.clear();

		if (m_sampler != VK_NULL_HANDLE)
			vkDestroySampler(driver->GetVkDevice(), m_sampler, nullptr);
		if (m_imageView != VK_NULL_HANDLE)
			vkDestroyImageView(driver->GetVkDevice(), m_imageView, nullptr);
		if (m_image != VK_NULL_HANDLE)
			vkDestroyImage(driver->GetVkDevice(), m_image, nullptr);
		if (m_memory != VK_NULL_HANDLE)
			vkFreeMemory(driver->GetVkDevice(), m_memory, nullptr);

		m_sampler = VK_NULL_HANDLE;
		m_imageView = VK_NULL_HANDLE;
		m_image = VK_NULL_HANDLE;
		m_memory = VK_NULL_HANDLE;
		m_allocated = false;
		m_layout = VK_IMAGE_LAYOUT_UNDEFINED;
	}

	uint32_t Texture::ComputeMipLevels() const
	{
		if (!m_desc.useMipMaps || m_desc.width == 0 || m_desc.height == 0)
			return 1;
		return static_cast<uint32_t>(std::floor(std::log2(static_cast<float>(std::max(m_desc.width, m_desc.height))))) + 1;
	}

	void Texture::Allocate(const Data::TextureDesc& p_desc)
	{
		DestroyImage();

		m_desc = p_desc;
		m_format = Utils::ToVkFormat(p_desc.internalFormat);
		m_mipChainUploaded = false;

		auto* driver = Context::Driver::GetInstance();
		OVASSERT(driver != nullptr, "Graphics::Texture used without a driver");
		const auto device = driver->GetVkDevice();

		const uint32_t mipLevels = ComputeMipLevels();
		const bool isCube = m_type == Types::ETextureType::TEXTURE_CUBE;

		VkImageCreateInfo imageInfo{};
		imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		imageInfo.flags = isCube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;
		imageInfo.imageType = VK_IMAGE_TYPE_2D;
		imageInfo.format = m_format;
		imageInfo.extent = { p_desc.width, p_desc.height, 1 };
		imageInfo.mipLevels = mipLevels;
		imageInfo.arrayLayers = isCube ? 6 : 1;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.usage = ComputeUsage(m_format, p_desc);
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

		OVASSERT(vkCreateImage(device, &imageInfo, nullptr, &m_image) == VK_SUCCESS,
			std::format("Failed to create texture image ({})", m_debugName));

		VkMemoryRequirements memReq{};
		vkGetImageMemoryRequirements(device, m_image, &memReq);

		VkMemoryAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
		allocInfo.allocationSize = memReq.size;
		allocInfo.memoryTypeIndex = driver->FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		OVASSERT(vkAllocateMemory(device, &allocInfo, nullptr, &m_memory) == VK_SUCCESS,
			"Failed to allocate texture memory");
		vkBindImageMemory(device, m_image, m_memory, 0);

		m_allocated = true;
		m_layout = VK_IMAGE_LAYOUT_UNDEFINED;

		Utils::ResourceTracking::NotifyTextureCreated(*this);

		CreateImageView();
		CreateSampler();
	}

	void Texture::CreateImageView()
	{
		auto* driver = Context::Driver::GetInstance();
		const auto device = driver->GetVkDevice();
		const bool isCube = m_type == Types::ETextureType::TEXTURE_CUBE;

		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = m_image;
		viewInfo.viewType = isCube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = m_format;
		viewInfo.subresourceRange.aspectMask = Utils::GetFormatAspectMask(m_format);
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = ComputeMipLevels();
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = isCube ? 6 : 1;

		OVASSERT(vkCreateImageView(device, &viewInfo, nullptr, &m_imageView) == VK_SUCCESS,
			"Failed to create texture image view");
	}

	void Texture::CreateSampler()
	{
		auto* driver = Context::Driver::GetInstance();
		const auto device = driver->GetVkDevice();

		if (m_sampler != VK_NULL_HANDLE)
		{
			vkDestroySampler(device, m_sampler, nullptr);
			m_sampler = VK_NULL_HANDLE;
		}

		VkSamplerMipmapMode mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
		const VkFilter minFilter = MinFilterToVk(m_desc.minFilter, mipmapMode);
		const VkFilter magFilter = m_desc.magFilter == Types::ETextureFilteringMode::NEAREST ?
			VK_FILTER_NEAREST : VK_FILTER_LINEAR;

		VkSamplerCreateInfo samplerInfo{};
		samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		samplerInfo.magFilter = magFilter;
		samplerInfo.minFilter = minFilter;
		samplerInfo.mipmapMode = mipmapMode;
		samplerInfo.addressModeU = Utils::ToVkAddressMode(m_desc.horizontalWrap);
		samplerInfo.addressModeV = Utils::ToVkAddressMode(m_desc.verticalWrap);
		samplerInfo.addressModeW = Utils::ToVkAddressMode(m_desc.verticalWrap);
		samplerInfo.mipLodBias = 0.0f;
		samplerInfo.anisotropyEnable = VK_FALSE;
		samplerInfo.maxAnisotropy = 1.0f;
		samplerInfo.compareEnable = VK_FALSE;
		samplerInfo.minLod = 0.0f;
		samplerInfo.maxLod = static_cast<float>(ComputeMipLevels());
		samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
		samplerInfo.unnormalizedCoordinates = VK_FALSE;

		// @note Border colors are always transparent black (VK_EXT_custom_border_color not enabled).

		OVASSERT(vkCreateSampler(device, &samplerInfo, nullptr, &m_sampler) == VK_SUCCESS,
			"Failed to create texture sampler");
	}

	Types::ETextureType Texture::GetType() const
	{
		return m_type;
	}

	bool Texture::IsValid() const
	{
		return m_allocated;
	}

	bool Texture::IsMutable() const
	{
		return m_desc.mutableDesc.has_value();
	}

	void Texture::Upload(const void* p_data, Types::EFormat /*p_format*/, Types::EPixelDataType /*p_type*/)
	{
		if (!m_allocated || !p_data)
			return;

		auto* driver = Context::Driver::GetInstance();
		const auto device = driver->GetVkDevice();

		const uint32_t bytesPerTexel = Utils::GetFormatBytesPerTexel(m_format);
		const uint64_t imageSize = static_cast<uint64_t>(m_desc.width) * m_desc.height * bytesPerTexel;
		const uint32_t layerCount = GetLayerCount();

		// Free previous staging buffers (uploads are rare; wait for safety)
		if (!m_pendingStaging.empty())
		{
			vkDeviceWaitIdle(device);
			for (auto& pending : m_pendingStaging)
			{
				if (pending.buffer != VK_NULL_HANDLE)
					vkDestroyBuffer(device, pending.buffer, nullptr);
				if (pending.memory != VK_NULL_HANDLE)
					vkFreeMemory(device, pending.memory, nullptr);
			}
			m_pendingStaging.clear();
		}

		VkBuffer stagingBuffer = VK_NULL_HANDLE;
		VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
		void* mapped = nullptr;
		driver->CreateHostVisibleBuffer(imageSize * layerCount, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
			stagingBuffer, stagingMemory, mapped);
		std::memcpy(mapped, p_data, static_cast<size_t>(imageSize * layerCount));

		m_pendingStaging.push_back(StagingBuffer{ stagingBuffer, stagingMemory });

		// Cube textures: p_data holds 6 faces back-to-back
		driver->ExecuteOneTimeCommands([&](VkCommandBuffer p_cmd) {
			// -> TRANSFER_DST
			TransitionLayout(p_cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
				Utils::GetFormatAspectMask(m_format));

			for (uint32_t layer = 0; layer < layerCount; ++layer)
			{
				VkBufferImageCopy region{};
				region.bufferOffset = imageSize * layer;
				region.bufferRowLength = 0;
				region.bufferImageHeight = 0;
				region.imageSubresource.aspectMask = Utils::GetFormatAspectMask(m_format);
				region.imageSubresource.mipLevel = 0;
				region.imageSubresource.baseArrayLayer = layer;
				region.imageSubresource.layerCount = 1;
				region.imageOffset = { 0, 0, 0 };
				region.imageExtent = { m_desc.width, m_desc.height, 1 };
				vkCmdCopyBufferToImage(p_cmd, stagingBuffer, m_image,
					VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
			}

			TransitionLayout(p_cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				Utils::GetFormatAspectMask(m_format));
		});

		if (!driver->IsFrameRecording())
		{
			// One-time submission already waited: staging can be freed now.
			vkDestroyBuffer(device, stagingBuffer, nullptr);
			vkFreeMemory(device, stagingMemory, nullptr);
			m_pendingStaging.pop_back();
		}
	}

	void Texture::GenerateMipmaps()
	{
		if (!m_allocated)
			return;

		const uint32_t mipLevels = ComputeMipLevels();
		if (mipLevels <= 1)
			return;

		auto* driver = Context::Driver::GetInstance();
		const VkImageAspectFlags aspect = Utils::GetFormatAspectMask(m_format);

		// Check blit support for the format
		VkFormatProperties props{};
		vkGetPhysicalDeviceFormatProperties(driver->GetVkPhysicalDevice(), m_format, &props);
		if (!(props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) ||
			!(props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT))
		{
			OVLOG_WARNING(std::format("Texture \"{}\" format does not support blitting; mipmaps not generated", m_debugName));
			return;
		}

		m_mipChainUploaded = true;

		int32_t mipWidth = static_cast<int32_t>(m_desc.width);
		int32_t mipHeight = static_cast<int32_t>(m_desc.height);

		const uint32_t layerCount = GetLayerCount();

		driver->ExecuteOneTimeCommands([&](VkCommandBuffer p_cmd) {
			VkImageLayout currentLayout = m_layout;

			for (uint32_t i = 1; i < mipLevels; ++i)
			{
				const int32_t nextWidth = std::max(mipWidth / 2, 1);
				const int32_t nextHeight = std::max(mipHeight / 2, 1);

				auto barrier = [&](uint32_t level, VkImageLayout oldLayout, VkImageLayout newLayout) {
					VkImageMemoryBarrier b{};
					b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
					b.oldLayout = oldLayout;
					b.newLayout = newLayout;
					b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
					b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
					b.image = m_image;
					b.subresourceRange.aspectMask = aspect;
					b.subresourceRange.baseMipLevel = level;
					b.subresourceRange.levelCount = 1;
					b.subresourceRange.baseArrayLayer = 0;
					b.subresourceRange.layerCount = layerCount;
					b.srcAccessMask = Context::Driver::GetSrcAccessMask(oldLayout);
					b.dstAccessMask = Context::Driver::GetDstAccessMask(newLayout);
					vkCmdPipelineBarrier(p_cmd,
						Context::Driver::GetSrcStage(oldLayout),
						Context::Driver::GetDstStage(newLayout),
						0, 0, nullptr, 0, nullptr, 1, &b);
				};

				barrier(i - 1, currentLayout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

				VkImageBlit blit{};
				blit.srcOffsets[1] = { mipWidth, mipHeight, 1 };
				blit.srcSubresource.aspectMask = aspect;
				blit.srcSubresource.mipLevel = i - 1;
				blit.srcSubresource.layerCount = layerCount;
				blit.dstOffsets[1] = { nextWidth, nextHeight, 1 };
				blit.dstSubresource.aspectMask = aspect;
				blit.dstSubresource.mipLevel = i;
				blit.dstSubresource.layerCount = layerCount;

				// dst level: contents are undefined after first generate; force TRANSFER_DST
				barrier(i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

				vkCmdBlitImage(p_cmd, m_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
					m_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);

				barrier(i - 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

				currentLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
				mipWidth = nextWidth;
				mipHeight = nextHeight;
			}

			// Last level -> SHADER_READ_ONLY
			VkImageMemoryBarrier b{};
			b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
			b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			b.image = m_image;
			b.subresourceRange.aspectMask = aspect;
			b.subresourceRange.baseMipLevel = mipLevels - 1;
			b.subresourceRange.levelCount = 1;
			b.subresourceRange.layerCount = layerCount;
			b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
			b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
			vkCmdPipelineBarrier(p_cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
				0, 0, nullptr, 0, nullptr, 1, &b);
		});

		m_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	}

	void Texture::Resize(uint32_t p_width, uint32_t p_height)
	{
		if (!m_allocated || (m_desc.width == p_width && m_desc.height == p_height))
			return;

		auto desc = m_desc;
		desc.width = p_width;
		desc.height = p_height;
		Allocate(desc);
	}

	const Data::TextureDesc& Texture::GetDesc() const
	{
		return m_desc;
	}

	void Texture::SetBorderColor(const OvMaths::FVector4& p_color)
	{
		m_borderColor = p_color;
		if (m_allocated)
			CreateSampler();
	}

	const std::string& Texture::GetDebugName() const
	{
		return m_debugName;
	}

	uint32_t Texture::GetID() const
	{
		return m_id;
	}

	VkImage Texture::GetVkImage() const
	{
		return m_image;
	}

	VkImageView Texture::GetVkImageView() const
	{
		return m_imageView;
	}

	VkSampler Texture::GetVkSampler() const
	{
		return m_sampler;
	}

	VkFormat Texture::GetVkFormat() const
	{
		return m_format;
	}

	VkImageLayout Texture::GetLayout() const
	{
		return m_layout;
	}

	uint32_t Texture::GetMipLevels() const
	{
		return ComputeMipLevels();
	}

	uint32_t Texture::GetLayerCount() const
	{
		return m_type == Types::ETextureType::TEXTURE_CUBE ? 6 : 1;
	}

	bool Texture::HasColorAttachment() const
	{
		return !Utils::IsDepthFormat(m_format);
	}

	bool Texture::HasDepthAttachment() const
	{
		return Utils::IsDepthFormat(m_format);
	}

	VkImageView Texture::GetLayerView(uint32_t p_layer, uint32_t p_aspectMask)
	{
		return GetMipLayerView(0, p_layer, p_aspectMask);
	}

	VkImageView Texture::GetMipView(uint32_t p_mipLevel, uint32_t p_aspectMask)
	{
		return GetMipLayerView(p_mipLevel, UINT32_MAX, p_aspectMask);
	}

	VkImageView Texture::GetMipLayerView(uint32_t p_mip, uint32_t p_layer, uint32_t p_aspectMask)
	{
		const uint64_t key = (static_cast<uint64_t>(p_mip) << 40) |
			(static_cast<uint64_t>(p_layer == UINT32_MAX ? 0xFFFFu : p_layer) << 8) |
			static_cast<uint64_t>(p_aspectMask & 0xFFu);

		if (auto it = m_layerViews.find(key); it != m_layerViews.end())
			return it->second;

		auto* driver = Context::Driver::GetInstance();
		const auto device = driver->GetVkDevice();

		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = m_image;
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = m_format;
		viewInfo.subresourceRange.aspectMask = p_aspectMask;
		viewInfo.subresourceRange.baseMipLevel = p_mip;
		viewInfo.subresourceRange.levelCount = 1;
		if (p_layer == UINT32_MAX)
		{
			viewInfo.subresourceRange.baseArrayLayer = 0;
			viewInfo.subresourceRange.layerCount = GetLayerCount();
		}
		else
		{
			viewInfo.subresourceRange.baseArrayLayer = p_layer;
			viewInfo.subresourceRange.layerCount = 1;
		}

		VkImageView view = VK_NULL_HANDLE;
		OVASSERT(vkCreateImageView(device, &viewInfo, nullptr, &view) == VK_SUCCESS,
			"Failed to create texture sub-view");
		m_layerViews.emplace(key, view);
		return view;
	}

	void Texture::TransitionLayout(VkCommandBuffer p_cmd, VkImageLayout p_newLayout, uint32_t p_aspectMask)
	{
		if (m_layout == p_newLayout)
			return;

		auto* driver = Context::Driver::GetInstance();
		driver->TransitionImage(p_cmd, m_image, m_layout, p_newLayout,
			p_aspectMask, GetMipLevels(), GetLayerCount());
		m_layout = p_newLayout;
	}

	void Texture::MarkRenderedTo()
	{
		m_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	}
}
