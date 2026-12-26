/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <OvMaths/FVector4.h>

#include <OvRendering/Data/TextureDesc.h>
#include <OvRendering/Types/ETextureType.h>

namespace OvRendering::Graphics
{
	/**
	* Represents a texture, used to store image data for the graphics context to use.
	* @note Vulkan-backed replacement for the former Graphics::Texture (OpenGL).
	* Unlike OpenGL, textures are not "bound" to slots: sampling goes through
	* descriptor sets built by materials (see OvRendering::Data::Material).
	* The image layout is tracked internally and transitioned by the driver
	* when the texture is attached to a framebuffer or sampled.
	*/
	class Texture final
	{
	public:
		/**
		* Creates a texture.
		* @param p_type The type of the texture (2D, Cube, etc.)
		* @param p_debugName A name used to identify the texture for debugging purposes
		*/
		Texture(Types::ETextureType p_type, std::string_view p_debugName = std::string_view{});

		/**
		* Destroys the texture.
		*/
		~Texture();

		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;
		Texture(Texture&&) = delete;
		Texture& operator=(Texture&&) = delete;

		/**
		* Returns the texture type.
		*/
		Types::ETextureType GetType() const;

		/**
		* Allocates memory for the texture.
		* @param p_desc
		*/
		void Allocate(const Data::TextureDesc& p_desc);

		/**
		* Returns true if the texture has been properly allocated.
		*/
		bool IsValid() const;

		/**
		* Returns true if the texture is mutable (renderable).
		*/
		bool IsMutable() const;

		/**
		* Uploads data to the texture (level 0). When the texture description
		* requested mipmaps, the full mip chain is generated on the CPU and
		* uploaded as well.
		* @param p_data Pointer to the data to upload.
		* @param p_format Format of the data.
		* @param p_type Type of the pixel data.
		*/
		void Upload(const void* p_data, Types::EFormat p_format, Types::EPixelDataType p_type);

		/**
		* Resizes the texture (content is discarded).
		* @param p_width
		* @param p_height
		*/
		void Resize(uint32_t p_width, uint32_t p_height);

		/**
		* Returns the texture descriptor structure.
		*/
		const Data::TextureDesc& GetDesc() const;

		/**
		* Generates mipmaps on the GPU from level 0 (used for render targets
		* such as reflection probe cubemaps, whose content is produced by
		* rendering). No-op for textures whose mip chain was uploaded.
		*/
		void GenerateMipmaps();

		/**
		* Sets the border color used by CLAMP_TO_BORDER sampling.
		* @param p_color
		*/
		void SetBorderColor(const OvMaths::FVector4& p_color);

		/**
		* Returns the debug name of the texture.
		*/
		const std::string& GetDebugName() const;

		/**
		* Returns a unique, engine-wide identifier for this texture.
		* @note Used by the resource tracking system and UI texture registry.
		* This used to be the OpenGL texture name.
		*/
		uint32_t GetID() const;

		/* ------ Vulkan handles (used by the driver, materials and OvUI) ------ */

		VkImage GetVkImage() const;
		VkImageView GetVkImageView() const;
		VkSampler GetVkSampler() const;
		VkFormat GetVkFormat() const;
		VkImageLayout GetLayout() const;
		uint32_t GetMipLevels() const;
		uint32_t GetLayerCount() const;
		bool HasColorAttachment() const;
		bool HasDepthAttachment() const;

		/**
		* Returns (creating on demand) an image view restricted to a single
		* mip level / array layer. Used for framebuffer attachments.
		*/
		VkImageView GetLayerView(uint32_t p_layer, uint32_t p_aspectMask);
		VkImageView GetMipView(uint32_t p_mipLevel, uint32_t p_aspectMask);

		/**
		* Records a layout transition barrier and updates the tracked layout.
		*/
		void TransitionLayout(VkCommandBuffer p_cmd, VkImageLayout p_newLayout, uint32_t p_aspectMask);

		/**
		* Marks the texture as sampled-ready after being rendered to.
		* Called by the driver when a render pass using this texture ends.
		*/
		void MarkRenderedTo();

	private:
		struct StagingBuffer
		{
			VkBuffer buffer = VK_NULL_HANDLE;
			VkDeviceMemory memory = VK_NULL_HANDLE;
		};

		VkImageView GetMipLayerView(uint32_t p_mip, uint32_t p_layer, uint32_t p_aspectMask);

		void DestroyImage();
		void CreateSampler();
		void CreateImageView();
		uint32_t ComputeMipLevels() const;

	private:
		const Types::ETextureType m_type;
		Data::TextureDesc m_desc;
		bool m_allocated = false;
		bool m_mipChainUploaded = false;
		std::string m_debugName;
		uint32_t m_id;

		VkImage m_image = VK_NULL_HANDLE;
		VkDeviceMemory m_memory = VK_NULL_HANDLE;
		VkImageView m_imageView = VK_NULL_HANDLE;
		VkSampler m_sampler = VK_NULL_HANDLE;
		VkFormat m_format = VK_FORMAT_UNDEFINED;
		VkImageLayout m_layout = VK_IMAGE_LAYOUT_UNDEFINED;
		std::vector<StagingBuffer> m_pendingStaging;
		std::unordered_map<uint64_t, VkImageView> m_layerViews;
		OvMaths::FVector4 m_borderColor = OvMaths::FVector4::Zero;
	};
}
