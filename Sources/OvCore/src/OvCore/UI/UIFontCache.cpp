/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/UI/UIFontCache.h>

OvCore::UI::UIFontCache::Entry OvCore::UI::UIFontCache::Resolve(const std::string& p_path, uint32_t p_pixelSize)
{
	const auto key = std::make_pair(p_path, p_pixelSize);

	auto it = m_entries.find(key);
	if (it == m_entries.end())
	{
		Stored stored;
		stored.font = UIFont::Load(p_path, p_pixelSize);

		if (stored.font)
		{
			using namespace baregl::types;

			auto texture = std::make_unique<baregl::Texture>(ETextureType::TEXTURE_2D, "UI Font Atlas");
			texture->Allocate({
				.width = stored.font->GetAtlasWidth(),
				.height = stored.font->GetAtlasHeight(),
				.minFilter = ETextureFilteringMode::LINEAR,
				.magFilter = ETextureFilteringMode::LINEAR,
				.horizontalWrap = ETextureWrapMode::CLAMP_TO_EDGE,
				.verticalWrap = ETextureWrapMode::CLAMP_TO_EDGE,
				.internalFormat = EInternalFormat::RGBA8,
				.useMipMaps = false
			});
			texture->Upload(stored.font->GetAtlasPixels().data(), EFormat::RGBA, EPixelDataType::UNSIGNED_BYTE);

			stored.texture = std::move(texture);
		}

		it = m_entries.emplace(key, std::move(stored)).first;
	}

	Entry entry;
	entry.font = it->second.font.get();
	entry.textureKey = it->second.texture ? reinterpret_cast<uint64_t>(it->second.texture.get()) : 0;
	return entry;
}
