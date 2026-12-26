/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/Framebuffer.h>
#include <OvRendering/Utils/Conversions.h>

namespace OvRendering::Graphics
{
	Framebuffer::Framebuffer(std::string_view p_name, Types::ETextureType p_type) :
		m_name(p_name),
		m_type(p_type)
	{
	}

	Framebuffer::~Framebuffer()
	{
		DestroyVkFramebuffer();
	}

	void Framebuffer::DestroyVkFramebuffer()
	{
		if (m_framebuffer == VK_NULL_HANDLE)
			return;

		if (auto* driver = Context::Driver::GetInstance())
			vkDestroyFramebuffer(driver->GetVkDevice(), m_framebuffer, nullptr);
		m_framebuffer = VK_NULL_HANDLE;
	}

	void Framebuffer::InvalidateVkObjects()
	{
		DestroyVkFramebuffer();
		m_isValidated = false;
		m_isValid = false;
	}

	bool Framebuffer::IsValid() const
	{
		return m_isValid;
	}

	const std::string& Framebuffer::GetName() const
	{
		return m_name;
	}

	Types::ETextureType Framebuffer::GetType() const
	{
		return m_type;
	}

	std::pair<uint32_t, uint32_t> Framebuffer::GetSize() const
	{
		if (auto* color = GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR))
			return { color->GetDesc().width, color->GetDesc().height };
		if (auto* depth = GetAttachment<Texture>(Types::EFramebufferAttachment::DEPTH))
			return { depth->GetDesc().width, depth->GetDesc().height };
		if (auto* depthRb = GetAttachment<Renderbuffer>(Types::EFramebufferAttachment::DEPTH_STENCIL))
			return { depthRb->GetWidth(), depthRb->GetHeight() };
		return { 0, 0 };
	}

	void Framebuffer::Attach(std::shared_ptr<Texture> p_attachment, Types::EFramebufferAttachment p_attachmentPoint)
	{
		if (p_attachment)
			AttachInternal<Texture>(p_attachment, p_attachmentPoint, p_attachment->GetType(), 0);
	}

	void Framebuffer::Attach(std::shared_ptr<Renderbuffer> p_attachment, Types::EFramebufferAttachment p_attachmentPoint)
	{
		if (p_attachment)
			AttachInternal<Renderbuffer>(p_attachment, p_attachmentPoint, Types::ETextureType::TEXTURE_2D, 0);
	}

	void Framebuffer::ClearAttachment(Types::EFramebufferAttachment p_attachment)
	{
		m_attachments.erase(p_attachment);
		InvalidateVkObjects();
	}

	void Framebuffer::Validate()
	{
		m_isValidated = false;
		DestroyVkFramebuffer();

		const bool hasColor = GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR) != nullptr;
		const bool hasDepth = GetAttachment<Texture>(Types::EFramebufferAttachment::DEPTH) != nullptr ||
			GetAttachment<Renderbuffer>(Types::EFramebufferAttachment::DEPTH_STENCIL) != nullptr;

		m_isValid = hasColor || hasDepth;

		if (!m_isValid)
			OVLOG_WARNING(std::format("Framebuffer \"{}\" validated with no attachments", m_name));

		m_isValidated = true;
	}

	void Framebuffer::Resize(uint32_t p_width, uint32_t p_height)
	{
		for (auto& [attachmentPoint, attachment] : m_attachments)
		{
			(void)attachmentPoint;
			if (attachment.colorTexture)
				attachment.colorTexture->Resize(p_width, p_height);
			if (attachment.depthTexture)
				attachment.depthTexture->Resize(p_width, p_height);
			if (attachment.depthRenderbuffer)
				attachment.depthRenderbuffer->Resize(p_width, p_height);
		}
		InvalidateVkObjects();
	}

	void Framebuffer::Bind()
	{
		if (auto* driver = Context::Driver::GetInstance())
			driver->SetRenderTarget(this);
	}

	void Framebuffer::Unbind()
	{
		if (auto* driver = Context::Driver::GetInstance())
			driver->ClearRenderTarget(this);
	}

	void Framebuffer::BlitToBackBuffer()
	{
		if (auto* driver = Context::Driver::GetInstance())
			driver->BlitFramebufferToBackbuffer(*this);
	}

	bool Framebuffer::HasColorAttachment() const
	{
		return GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR) != nullptr;
	}

	bool Framebuffer::HasDepthAttachment() const
	{
		return GetAttachment<Texture>(Types::EFramebufferAttachment::DEPTH) != nullptr ||
			GetAttachment<Renderbuffer>(Types::EFramebufferAttachment::DEPTH_STENCIL) != nullptr;
	}

	VkFormat Framebuffer::GetColorFormat() const
	{
		if (auto* color = GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR))
			return color->GetVkFormat();
		return VK_FORMAT_UNDEFINED;
	}

	VkFormat Framebuffer::GetDepthFormat() const
	{
		if (auto* depth = GetAttachment<Texture>(Types::EFramebufferAttachment::DEPTH))
			return depth->GetVkFormat();
		if (auto* depthRb = GetAttachment<Renderbuffer>(Types::EFramebufferAttachment::DEPTH_STENCIL))
			return depthRb->GetVkFormat();
		return VK_FORMAT_UNDEFINED;
	}

	void Framebuffer::SetLayer(uint32_t p_layer)
	{
		auto it = m_attachments.find(Types::EFramebufferAttachment::COLOR);
		uint32_t currentLayer = it != m_attachments.end() ? it->second.layer : 0;
		if (currentLayer == p_layer)
			return;

		auto* driver = Context::Driver::GetInstance();

		// End the current render pass (if any) on this framebuffer so the
		// next draw re-begins it against the newly selected layer.
		if (driver && driver->GetRenderTarget() == this)
		{
			driver->ClearRenderTarget(this);
			driver->SetRenderTarget(this);
		}

		if (it != m_attachments.end())
			it->second.layer = p_layer;

		InvalidateVkObjects();
	}

	uint32_t Framebuffer::GetLayer() const
	{
		auto it = m_attachments.find(Types::EFramebufferAttachment::COLOR);
		return it != m_attachments.end() ? it->second.layer : 0;
	}

	bool Framebuffer::IsValidated() const
	{
		return m_isValidated;
	}

	VkRenderPass Framebuffer::GetRenderPass() const
	{
		auto* driver = Context::Driver::GetInstance();
		if (!driver)
			return VK_NULL_HANDLE;
		return driver->CreateFramebufferRenderPass(GetColorFormat(), GetDepthFormat());
	}

	VkFramebuffer Framebuffer::GetVkFramebuffer() const
	{
		if (m_framebuffer != VK_NULL_HANDLE)
			return m_framebuffer;

		auto* driver = Context::Driver::GetInstance();
		if (!driver)
			return VK_NULL_HANDLE;
		const auto device = driver->GetVkDevice();

		std::vector<VkImageView> attachments;

		if (auto* color = GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR))
		{
			attachments.push_back(color->GetLayerView(GetLayer(), VK_IMAGE_ASPECT_COLOR_BIT));
		}

		if (auto* depth = GetAttachment<Texture>(Types::EFramebufferAttachment::DEPTH))
		{
			attachments.push_back(depth->GetMipView(0, Utils::GetFormatAspectMask(depth->GetVkFormat())));
		}
		else if (auto* depthRb = GetAttachment<Renderbuffer>(Types::EFramebufferAttachment::DEPTH_STENCIL))
		{
			attachments.push_back(depthRb->GetVkImageView());
		}

		if (attachments.empty())
			return VK_NULL_HANDLE;

		const auto [width, height] = GetSize();

		VkFramebufferCreateInfo fbInfo{};
		fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		fbInfo.renderPass = GetRenderPass();
		fbInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
		fbInfo.pAttachments = attachments.data();
		fbInfo.width = width;
		fbInfo.height = height;
		fbInfo.layers = 1;

		if (vkCreateFramebuffer(device, &fbInfo, nullptr, &m_framebuffer) != VK_SUCCESS)
		{
			OVLOG_ERROR(std::format("Failed to create Vulkan framebuffer \"{}\"", m_name));
			return VK_NULL_HANDLE;
		}

		return m_framebuffer;
	}

	std::vector<uint8_t> Framebuffer::ReadPixels(
		const OvMaths::FVector2& p_position,
		const OvMaths::FVector2& p_rectSize,
		Types::EPixelDataFormat p_format,
		Types::EPixelDataType p_type
	) const
	{
		std::vector<uint8_t> result;

		auto* colorTexture = GetAttachment<Texture>(Types::EFramebufferAttachment::COLOR);
		if (!colorTexture || !colorTexture->IsValid())
			return result;

		auto* driver = Context::Driver::GetInstance();
		if (!driver)
			return result;
		const auto device = driver->GetVkDevice();

		const uint32_t width = static_cast<uint32_t>(p_rectSize.x);
		const uint32_t height = static_cast<uint32_t>(p_rectSize.y);
		if (width == 0 || height == 0)
			return result;

		const VkFormat srcFormat = colorTexture->GetVkFormat();
		const uint32_t srcBytesPerTexel = Utils::GetFormatBytesPerTexel(srcFormat);
		const uint64_t stagingSize = static_cast<uint64_t>(width) * height * srcBytesPerTexel;

		VkBuffer stagingBuffer = VK_NULL_HANDLE;
		VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
		void* mapped = nullptr;
		driver->CreateHostVisibleBuffer(stagingSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
			stagingBuffer, stagingMemory, mapped);

		// If this framebuffer is the current render target, close its render pass first
		driver->ClearRenderTarget(const_cast<Framebuffer*>(this));

		const bool wasRecording = driver->IsFrameRecording();

		driver->ExecuteOneTimeCommands([&](VkCommandBuffer p_cmd) {
			if (colorTexture->GetLayout() != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)
				colorTexture->TransitionLayout(p_cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);

			VkBufferImageCopy region{};
			region.bufferOffset = 0;
			region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			region.imageSubresource.mipLevel = 0;
			region.imageSubresource.baseArrayLayer = GetLayer();
			region.imageSubresource.layerCount = 1;
			region.imageOffset = {
				static_cast<int32_t>(p_position.x),
				static_cast<int32_t>(p_position.y), 0 };
			region.imageExtent = { width, height, 1 };

			vkCmdCopyImageToBuffer(p_cmd, colorTexture->GetVkImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
				stagingBuffer, 1, &region);

			colorTexture->TransitionLayout(p_cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);
		});

		if (wasRecording)
			driver->SubmitAndWait();

		// ---- Convert to the requested format/type ----
		const bool srcIsFloat = srcFormat == VK_FORMAT_R32G32B32A32_SFLOAT ||
			srcFormat == VK_FORMAT_R16G16B16A16_SFLOAT ||
			srcFormat == VK_FORMAT_R32_SFLOAT || srcFormat == VK_FORMAT_R32G32_SFLOAT ||
			srcFormat == VK_FORMAT_R16_SFLOAT || srcFormat == VK_FORMAT_R16G16_SFLOAT;

		auto readSrcTexel = [&](uint32_t p_index, float outRGBA[4]) {
			outRGBA[0] = outRGBA[1] = outRGBA[2] = 0.0f;
			outRGBA[3] = 1.0f;
			const uint8_t* src = static_cast<const uint8_t*>(mapped) + p_index * srcBytesPerTexel;
			if (srcIsFloat)
			{
				if (srcFormat == VK_FORMAT_R32G32B32A32_SFLOAT)
				{
					const float* f = reinterpret_cast<const float*>(src);
					outRGBA[0] = f[0]; outRGBA[1] = f[1]; outRGBA[2] = f[2]; outRGBA[3] = f[3];
				}
				else if (srcFormat == VK_FORMAT_R16G16B16A16_SFLOAT)
				{
					// Half floats: approximate via bit conversion
					auto halfToFloat = [](uint16_t h) -> float {
						uint32_t sign = (h >> 15) & 1;
						uint32_t exp = (h >> 10) & 0x1F;
						uint32_t frac = h & 0x3FF;
						if (exp == 0)
							return (sign ? -1.0f : 1.0f) * (frac / 1024.0f) * 0.0f;
						if (exp == 31)
							return sign ? -INFINITY : INFINITY;
						return (sign ? -1.0f : 1.0f) * std::pow(2.0f, static_cast<float>(exp) - 15) * (1.0f + frac / 1024.0f);
					};
					const uint16_t* hf = reinterpret_cast<const uint16_t*>(src);
					outRGBA[0] = halfToFloat(hf[0]); outRGBA[1] = halfToFloat(hf[1]);
					outRGBA[2] = halfToFloat(hf[2]); outRGBA[3] = hf[3] ? halfToFloat(hf[3]) : 1.0f;
				}
				else
				{
					const float* f = reinterpret_cast<const float*>(src);
					const uint32_t comps = std::min<uint32_t>(srcBytesPerTexel / 4, 4);
					for (uint32_t i = 0; i < comps; ++i)
						outRGBA[i] = f[i];
				}
			}
			else
			{
				const uint32_t comps = std::min<uint32_t>(srcBytesPerTexel, 4);
				for (uint32_t i = 0; i < comps; ++i)
					outRGBA[i] = static_cast<float>(src[i]) / 255.0f;
				if (srcFormat == VK_FORMAT_B8G8R8A8_UNORM || srcFormat == VK_FORMAT_B8G8R8A8_SRGB)
					std::swap(outRGBA[0], outRGBA[2]);
			}
		};

		const uint32_t dstTypeSize = Utils::GetPixelDataTypeSize(p_type);
		const bool dstIsFloat = p_type == Types::EPixelDataType::FLOAT || p_type == Types::EPixelDataType::DOUBLE;
		uint32_t dstChannels = 4;
		switch (p_format)
		{
		case Types::EPixelDataFormat::RED: dstChannels = 1; break;
		case Types::EPixelDataFormat::RG: dstChannels = 2; break;
		case Types::EPixelDataFormat::RGB:
		case Types::EPixelDataFormat::BGR: dstChannels = 3; break;
		default: dstChannels = 4; break;
		}

		result.resize(static_cast<size_t>(width) * height * dstChannels * dstTypeSize);

		const uint32_t pixelCount = width * height;
		for (uint32_t i = 0; i < pixelCount; ++i)
		{
			float rgba[4];
			readSrcTexel(i, rgba);

			float channelValues[4] = { rgba[0], rgba[1], rgba[2], rgba[3] };
			if (p_format == Types::EPixelDataFormat::BGR || p_format == Types::EPixelDataFormat::BGRA)
				std::swap(channelValues[0], channelValues[2]);

			uint8_t* dst = result.data() + static_cast<size_t>(i) * dstChannels * dstTypeSize;
			for (uint32_t c = 0; c < dstChannels; ++c)
			{
				const float v = channelValues[c];
				switch (p_type)
				{
				case Types::EPixelDataType::UNSIGNED_BYTE:
					dst[c] = static_cast<uint8_t>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
					break;
				case Types::EPixelDataType::BYTE:
					dst[c] = static_cast<uint8_t>(static_cast<int8_t>(std::clamp(v, -1.0f, 1.0f) * 127.0f));
					break;
				case Types::EPixelDataType::UNSIGNED_SHORT:
					*reinterpret_cast<uint16_t*>(dst + c * 2) = static_cast<uint16_t>(std::clamp(v, 0.0f, 1.0f) * 65535.0f);
					break;
				case Types::EPixelDataType::SHORT:
					*reinterpret_cast<int16_t*>(dst + c * 2) = static_cast<int16_t>(std::clamp(v, -1.0f, 1.0f) * 32767.0f);
					break;
				case Types::EPixelDataType::UNSIGNED_INT:
					*reinterpret_cast<uint32_t*>(dst + c * 4) = static_cast<uint32_t>(std::clamp(v, 0.0f, 1.0f) * 4294967295.0f);
					break;
				case Types::EPixelDataType::INT:
					*reinterpret_cast<int32_t*>(dst + c * 4) = static_cast<int32_t>(std::clamp(v, -1.0f, 1.0f) * 2147483647.0f);
					break;
				case Types::EPixelDataType::DOUBLE:
					*reinterpret_cast<double*>(dst + c * 8) = static_cast<double>(v);
					break;
				default: // FLOAT
					*reinterpret_cast<float*>(dst + c * 4) = v;
					break;
				}
			}
			(void)dstIsFloat;
		}

		vkUnmapMemory(device, stagingMemory);
		vkDestroyBuffer(device, stagingBuffer, nullptr);
		vkFreeMemory(device, stagingMemory, nullptr);

		return result;
	}
}
