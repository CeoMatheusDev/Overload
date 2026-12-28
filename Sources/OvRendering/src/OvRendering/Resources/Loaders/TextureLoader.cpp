/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <memory>

#include <OvDebug/Logger.h>
#include <baregl/detail/glad/glad.h>
#include <OvRendering/Data/Image.h>
#include <OvRendering/Resources/Loaders/TextureLoader.h>
#include <OvTools/Utils/PathParser.h>

namespace
{
	// GL_TEXTURE_MAX_ANISOTROPY_EXT: not exposed by the glad headers, and core
	// since OpenGL 4.6. Querying the supported maximum first keeps this a
	// no-op on drivers/contexts without anisotropic filtering support.
	constexpr int32_t kMaxAnisotropyParam = 0x84FE;

	void ApplyAnisotropicFiltering(baregl::Texture& p_texture, int32_t p_desiredSamples)
	{
		static const int32_t kMaxSupportedAnisotropy = [] {
			int32_t maxAniso = 0;
			if (glad_glGetIntegerv)
			{
				glGetIntegerv(kMaxAnisotropyParam, &maxAniso);
			}
			return maxAniso;
		}();

		if (glad_glTextureParameterf && kMaxSupportedAnisotropy > 1)
		{
			const auto samples = std::min(p_desiredSamples, kMaxSupportedAnisotropy);
			glTextureParameterf(p_texture.GetID(), kMaxAnisotropyParam, static_cast<GLfloat>(samples));
		}
	}

	void PrepareTexture(
		baregl::Texture& p_texture,
		const void* p_data,
		baregl::types::ETextureFilteringMode p_minFilter,
		baregl::types::ETextureFilteringMode p_magFilter,
		baregl::types::ETextureWrapMode p_horizontalWrapMode,
		baregl::types::ETextureWrapMode p_verticalWrapMode,
		uint32_t p_width,
		uint32_t p_height,
		bool p_generateMipmap,
		bool p_hdr
	)
	{
		using namespace baregl::types;

		p_texture.Allocate({
			.width = p_width,
			.height = p_height,
			.minFilter = p_minFilter,
			.magFilter = p_magFilter,
			.horizontalWrap = p_horizontalWrapMode,
			.verticalWrap = p_verticalWrapMode,
			.internalFormat = p_hdr ? EInternalFormat::RGBA32F : EInternalFormat::RGBA8,
			.useMipMaps = p_generateMipmap
		});

		p_texture.Upload(p_data, EFormat::RGBA, p_hdr ? EPixelDataType::FLOAT : EPixelDataType::UNSIGNED_BYTE);

		if (p_generateMipmap)
		{
			p_texture.GenerateMipmaps();
		}

		// Anisotropic filtering dramatically reduces texture shimmering and
		// blurring at grazing viewing angles (floors, roads, walls seen from
		// a low camera). It is a pure sampling improvement, so it is safe to
		// enable for every texture kind (color, data maps and HDR alike).
		if (p_generateMipmap && p_width > 1 && p_height > 1)
		{
			ApplyAnisotropicFiltering(p_texture, 16);
		}
	}
}

OvRendering::Resources::Texture* OvRendering::Resources::Loaders::TextureLoader::Create(
	const std::string& p_filepath,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	if (Data::Image image{ p_filepath })
	{
		auto texture = std::make_unique<baregl::Texture>(
			baregl::types::ETextureType::TEXTURE_2D,
			OvTools::Utils::PathParser::GetElementName(p_filepath)
		);

		PrepareTexture(
			*texture,
			image.data,
			p_minFilter,
			p_magFilter,
			p_horizontalWrapMode,
			p_verticalWrapMode,
			image.width,
			image.height,
			p_generateMipmap,
			image.isHDR
		);

		return new Texture{ p_filepath, std::move(texture) };
	}

	return nullptr;
}

OvRendering::Resources::Texture* OvRendering::Resources::Loaders::TextureLoader::CreatePixel(
	uint8_t r,
	uint8_t g,
	uint8_t b,
	uint8_t a
)
{
	std::array<uint8_t, 4> colorData = { r, g, b, a };

	return OvRendering::Resources::Loaders::TextureLoader::CreateFromMemory(
		colorData.data(), 1, 1,
		baregl::types::ETextureFilteringMode::NEAREST,
		baregl::types::ETextureFilteringMode::NEAREST,
		baregl::types::ETextureWrapMode::REPEAT,
		baregl::types::ETextureWrapMode::REPEAT,
		false
	);
}

OvRendering::Resources::Texture* OvRendering::Resources::Loaders::TextureLoader::CreateFromMemory(
	const uint8_t* p_data,
	uint32_t p_width,
	uint32_t p_height,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	auto texture = std::make_unique<baregl::Texture>(baregl::types::ETextureType::TEXTURE_2D, "FromMemory");

	PrepareTexture(
		*texture,
		p_data,
		p_minFilter,
		p_magFilter,
		p_horizontalWrapMode,
		p_verticalWrapMode,
		p_width,
		p_height,
		p_generateMipmap,
		false
	);

	return new Texture("", std::move(texture));
}

OvRendering::Resources::Texture* OvRendering::Resources::Loaders::TextureLoader::CreateFromEncodedMemory(
	const uint8_t* p_data,
	size_t p_size,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	if (Data::Image image{ p_data, p_size })
	{
		auto texture = std::make_unique<baregl::Texture>(baregl::types::ETextureType::TEXTURE_2D, "FromEncodedMemory");

		PrepareTexture(
			*texture,
			image.data,
			p_minFilter,
			p_magFilter,
			p_horizontalWrapMode,
			p_verticalWrapMode,
			image.width,
			image.height,
			p_generateMipmap,
			image.isHDR
		);

		return new Texture("", std::move(texture));
	}

	return nullptr;
}

void OvRendering::Resources::Loaders::TextureLoader::Reload(
	Texture& p_texture,
	const std::string& p_filePath,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	if (Data::Image image{ p_filePath })
	{
		auto texture = std::make_unique<baregl::Texture>(
			baregl::types::ETextureType::TEXTURE_2D,
			OvTools::Utils::PathParser::GetElementName(p_filePath)
		);

		PrepareTexture(
			*texture,
			image.data,
			p_minFilter,
			p_magFilter,
			p_horizontalWrapMode,
			p_verticalWrapMode,
			image.width,
			image.height,
			p_generateMipmap,
			image.isHDR
		);

		p_texture.SetTexture(std::move(texture));
	}
}

void OvRendering::Resources::Loaders::TextureLoader::ReloadFromMemory(
	Texture& p_texture,
	const uint8_t* p_data,
	uint32_t p_width,
	uint32_t p_height,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	auto texture = std::make_unique<baregl::Texture>(baregl::types::ETextureType::TEXTURE_2D, "FromMemory");

	PrepareTexture(
		*texture,
		p_data,
		p_minFilter,
		p_magFilter,
		p_horizontalWrapMode,
		p_verticalWrapMode,
		p_width,
		p_height,
		p_generateMipmap,
		false
	);

	p_texture.SetTexture(std::move(texture));
}

void OvRendering::Resources::Loaders::TextureLoader::ReloadFromEncodedMemory(
	Texture& p_texture,
	const uint8_t* p_data,
	size_t p_size,
	baregl::types::ETextureFilteringMode p_minFilter,
	baregl::types::ETextureFilteringMode p_magFilter,
	baregl::types::ETextureWrapMode p_horizontalWrapMode,
	baregl::types::ETextureWrapMode p_verticalWrapMode,
	bool p_generateMipmap
)
{
	if (Data::Image image{ p_data, p_size })
	{
		auto texture = std::make_unique<baregl::Texture>(baregl::types::ETextureType::TEXTURE_2D, "FromEncodedMemory");

		PrepareTexture(
			*texture,
			image.data,
			p_minFilter,
			p_magFilter,
			p_horizontalWrapMode,
			p_verticalWrapMode,
			image.width,
			image.height,
			p_generateMipmap,
			image.isHDR
		);

		p_texture.SetTexture(std::move(texture));
	}
}

bool OvRendering::Resources::Loaders::TextureLoader::Destroy(Texture*& p_textureInstance)
{
	if (p_textureInstance)
	{
		delete p_textureInstance;
		p_textureInstance = nullptr;
		return true;
	}

	return false;
}
