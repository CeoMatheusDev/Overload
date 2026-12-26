/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <OvMaths/FVector2.h>

#include <OvRendering/Graphics/Renderbuffer.h>
#include <OvRendering/Graphics/Texture.h>
#include <OvRendering/Types/EFramebufferAttachment.h>
#include <OvRendering/Types/EPixelDataFormat.h>
#include <OvRendering/Types/EPixelDataType.h>
#include <OvRendering/Types/ETextureType.h>

namespace OvRendering::Graphics
{
	class Framebuffer final
	{
	public:
		/**
		* Creates a framebuffer
		* @param p_name Unique identifier of the framebuffer
		* @param p_type Type of the framebuffer (2D, Cube, etc.)
		*/
		Framebuffer(std::string_view p_name, Types::ETextureType p_type = Types::ETextureType::TEXTURE_2D);

		/**
		* Destroys the framebuffer
		*/
		~Framebuffer();

		Framebuffer(const Framebuffer&) = delete;
		Framebuffer& operator=(const Framebuffer&) = delete;
		Framebuffer(Framebuffer&&) = delete;
		Framebuffer& operator=(Framebuffer&&) = delete;

		/**
		* Returns true if the framebuffer is valid
		*/
		bool IsValid() const;

		/**
		* The name of the framebuffer
		*/
		const std::string& GetName() const;

		/**
		* The type of the framebuffer
		*/
		Types::ETextureType GetType() const;

		/**
		* Returns the framebuffer size
		*/
		std::pair<uint32_t, uint32_t> GetSize() const;

		/**
		* Attaches a texture to the framebuffer at the given attachment point
		*/
		template <typename T>
		void Attach(T& p_attachment, Types::ETextureType p_type);

		/**
		* Attaches a texture to the framebuffer at the given attachment point and layer (cubemap face)
		*/
		template <typename T>
		void Attach(T& p_attachment, Types::ETextureType p_type, uint32_t p_layer);

		/**
		* Attaches an object to the framebuffer at the given attachment point
		*/
		template <typename T>
		void Attach(T& p_attachment, Types::EFramebufferAttachment p_attachmentPoint);

		/**
		* Attaches a shared texture to the framebuffer at the given attachment point
		*/
		void Attach(std::shared_ptr<Texture> p_attachment, Types::EFramebufferAttachment p_attachmentPoint);

		/**
		* Attaches a shared renderbuffer to the framebuffer at the given attachment point
		*/
		void Attach(std::shared_ptr<Renderbuffer> p_attachment, Types::EFramebufferAttachment p_attachmentPoint);

		/**
		* Returns the attachment at the given attachment point
		* @note The name of the template type (T) must match the attachment type
		*/
		template <typename T>
		T* GetAttachment(Types::EFramebufferAttachment p_attachment) const;

		/**
		* Clears the attachment from the framebuffer at the given attachment point
		*/
		void ClearAttachment(Types::EFramebufferAttachment p_attachment);

		/**
		* Binds the framebuffer as the current render target
		*/
		void Bind();

		/**
		* Unbinds the framebuffer (falls back to the default framebuffer)
		*/
		void Unbind();

		/**
		* Checks if the framebuffer is complete and can be used for rendering
		*/
		void Validate();

		/**
		* Resizes the framebuffer and its attachments
		* @param p_width
		* @param p_height
		*/
		void Resize(uint32_t p_width, uint32_t p_height);

		/**
		* Blits the framebuffer content to the default framebuffer (swapchain)
		* @note In Vulkan, this records a blit/copy into the swapchain image
		* of the current frame
		*/
		void BlitToBackBuffer();

		/**
		* Reads pixels from the framebuffer
		* @note Layout: RGBA8 data is converted to the requested format. Pixel
		* data is returned top-aligned: the first row corresponds to the top of
		* the image, matching the former OpenGL behave.
		* @return Owning byte buffer containing the pixel data
		*/
		std::vector<uint8_t> ReadPixels(
			const OvMaths::FVector2& p_position,
			const OvMaths::FVector2& p_rectSize,
			Types::EPixelDataFormat p_format,
			Types::EPixelDataType p_type
		) const;

		/* ---- Extensions used by the Vulkan driver ---- */

		/**
		* Returns true if the framebuffer has a color attachment
		*/
		bool HasColorAttachment() const;

		/**
		* Returns the Vulkan format of the color attachment
		* (VK_FORMAT_UNDEFINED if the framebuffer has no color attachment)
		*/
		VkFormat GetColorFormat() const;

		/**
		* Returns the Vulkan format of the depth/stencil attachment
		* (VK_FORMAT_UNDEFINED if none)
		*/
		VkFormat GetDepthFormat() const;

		/**
		* Returns true if the framebuffer has a depth/stencil attachment
		*/
		bool HasDepthAttachment() const;

		/**
		* Returns the attachment layer index (cubemap face) currently targeted
		*/
		uint32_t GetLayer() const;

		/**
		* Selects the attachment layer (cubemap face) targeted by the framebuffer.
		* If this framebuffer is currently bound, its render pass is ended so the
		* next draw starts a new render pass on the selected layer.
		* @param p_layer
		*/
		void SetLayer(uint32_t p_layer);

		/**
		* Returns true if the framebuffer contents have been validated
		* (extensions have been applied)
		*/
		bool IsValidated() const;

		/**
		* Returns the Vulkan render pass created for this framebuffer
		*/
		VkRenderPass GetRenderPass() const;

		/**
		* Returns the framebuffer's Vulkan framebuffer object for the current
		* attachment layout (created on demand)
		*/
		VkFramebuffer GetVkFramebuffer() const;

	private:
		void DestroyVkFramebuffer();
		void InvalidateVkObjects();

	private:
		struct Attachment
		{
			std::shared_ptr<Texture> colorTexture;
			std::shared_ptr<Texture> depthTexture;
			std::shared_ptr<Renderbuffer> depthRenderbuffer;
			uint32_t layer = 0;
			Types::ETextureType textureType = Types::ETextureType::TEXTURE_2D;
		};

		template <typename T>
		void AttachInternal(std::shared_ptr<T> p_attachment, Types::EFramebufferAttachment p_attachmentPoint, Types::ETextureType p_type, uint32_t p_layer);

		std::string m_name;
		Types::ETextureType m_type;
		std::unordered_map<Types::EFramebufferAttachment, Attachment> m_attachments;
		bool m_isValid = false;
		mutable bool m_isValidated = false;
		mutable VkRenderPass m_renderPass = VK_NULL_HANDLE;
		mutable VkFramebuffer m_framebuffer = VK_NULL_HANDLE;
		mutable VkFormat m_colorFormat = VK_FORMAT_UNDEFINED;
		mutable VkFormat m_depthFormat = VK_FORMAT_UNDEFINED;
	};

	// ---- Attach / GetAttachment definitions ----

	template <typename T>
	void Framebuffer::AttachInternal(std::shared_ptr<T> p_attachment, Types::EFramebufferAttachment p_attachmentPoint, Types::ETextureType p_type, uint32_t p_layer)
	{
		Attachment& attachment = m_attachments[p_attachmentPoint];
		attachment.textureType = p_type;
		attachment.layer = p_layer;

		if constexpr (std::is_same_v<T, Texture>)
		{
			if (p_attachmentPoint == Types::EFramebufferAttachment::COLOR)
				attachment.colorTexture = p_attachment;
			else
				attachment.depthTexture = p_attachment;
		}
		else if constexpr (std::is_same_v<T, Renderbuffer>)
		{
			attachment.depthRenderbuffer = p_attachment;
		}

		InvalidateVkObjects();
	}

	template <typename T>
	void Framebuffer::Attach(T& p_attachment, Types::ETextureType p_type)
	{
		Attach<T>(p_attachment, p_type, 0);
	}

	template <typename T>
	void Framebuffer::Attach(T& p_attachment, Types::ETextureType p_type, uint32_t p_layer)
	{
		AttachInternal<T>(std::shared_ptr<T>(&p_attachment, [](T*) {}), Types::EFramebufferAttachment::COLOR, p_type, p_layer);
	}

	template <typename T>
	void Framebuffer::Attach(T& p_attachment, Types::EFramebufferAttachment p_attachmentPoint)
	{
		AttachInternal<T>(std::shared_ptr<T>(&p_attachment, [](T*) {}), p_attachmentPoint, Types::ETextureType::TEXTURE_2D, 0);
	}

	template <typename T>
	T* Framebuffer::GetAttachment(Types::EFramebufferAttachment p_attachment) const
	{
		auto it = m_attachments.find(p_attachment);
		if (it == m_attachments.end())
		{
			// Fallback: search every attachment slot (e.g. renderbuffer attached at
			// DEPTH queried at DEPTH_STENCIL, and vice versa)
			for (const auto& [point, attachment] : m_attachments)
			{
				(void)point;
				if constexpr (std::is_same_v<T, Texture>)
				{
					if (p_attachment == Types::EFramebufferAttachment::COLOR && attachment.colorTexture)
						return attachment.colorTexture.get();
					if (p_attachment != Types::EFramebufferAttachment::COLOR && attachment.depthTexture)
						return attachment.depthTexture.get();
				}
				else if constexpr (std::is_same_v<T, Renderbuffer>)
				{
					if (attachment.depthRenderbuffer)
						return attachment.depthRenderbuffer.get();
				}
			}
			return nullptr;
		}

		if constexpr (std::is_same_v<T, Texture>)
		{
			if (p_attachment == Types::EFramebufferAttachment::COLOR)
				return it->second.colorTexture.get();
			return it->second.depthTexture.get();
		}
		else if constexpr (std::is_same_v<T, Renderbuffer>)
		{
			if (it->second.depthRenderbuffer)
				return it->second.depthRenderbuffer.get();
			// Fallback to any slot holding a renderbuffer
			for (const auto& [point, attachment] : m_attachments)
			{
				(void)point;
				if (attachment.depthRenderbuffer)
					return attachment.depthRenderbuffer.get();
			}
			return nullptr;
		}
		else
		{
			return nullptr;
		}
	}
}
