#include <algorithm>
#include <cmath>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <OvCore/UI/UIFont.h>

namespace
{
	struct RasterizedGlyph
	{
		std::vector<uint8_t> coverage;	// 8-bit coverage, top-down, width * height
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t atlasX = 0;
		uint32_t atlasY = 0;
	};
}

size_t OvCore::UI::UIFont::ToIndex(char p_char)
{
	return static_cast<size_t>(static_cast<unsigned char>(p_char) - static_cast<unsigned char>(kFirstChar));
}

std::unique_ptr<OvCore::UI::UIFont> OvCore::UI::UIFont::Load(const std::string& p_path, uint32_t p_pixelSize)
{
	if (p_pixelSize == 0 || p_pixelSize > kMaxPixelSize)
	{
		return nullptr;
	}

	FT_Library library = nullptr;
	if (FT_Init_FreeType(&library) != 0)
	{
		return nullptr;
	}

	FT_Face face = nullptr;
	if (FT_New_Face(library, p_path.c_str(), 0, &face) != 0)
	{
		FT_Done_FreeType(library);
		return nullptr;
	}

	FT_Set_Pixel_Sizes(face, 0, p_pixelSize);

	auto font = std::unique_ptr<UIFont>(new UIFont());
	font->m_pixelSize = p_pixelSize;
	font->m_ascender = static_cast<float>(face->size->metrics.ascender) / 64.0f;
	font->m_descender = static_cast<float>(face->size->metrics.descender) / 64.0f;
	font->m_lineHeight = static_cast<float>(face->size->metrics.height) / 64.0f;

	// Rasterize every printable character first, then pack them into shelves
	std::array<RasterizedGlyph, kCharCount> bitmaps{};
	const bool hasKerning = FT_HAS_KERNING(face);

	for (size_t i = 0; i < kCharCount; ++i)
	{
		const char character = static_cast<char>(kFirstChar + static_cast<char>(i));
		if (FT_Load_Char(face, static_cast<FT_ULong>(static_cast<unsigned char>(character)), FT_LOAD_RENDER) != 0)
		{
			continue;
		}

		const FT_GlyphSlot slot = face->glyph;
		UIGlyph& glyph = font->m_glyphs[i];
		glyph.advance = static_cast<float>(slot->advance.x) / 64.0f;

		const auto& bitmap = slot->bitmap;
		if (bitmap.width == 0 || bitmap.rows == 0 || bitmap.pixel_mode != FT_PIXEL_MODE_GRAY)
		{
			continue;
		}

		glyph.hasBitmap = true;
		glyph.bearing = { static_cast<float>(slot->bitmap_left), static_cast<float>(slot->bitmap_top) };
		glyph.size = { static_cast<float>(bitmap.width), static_cast<float>(bitmap.rows) };

		RasterizedGlyph& raster = bitmaps[i];
		raster.width = std::min<uint32_t>(bitmap.width, kAtlasWidth);
		raster.height = bitmap.rows;
		raster.coverage.resize(static_cast<size_t>(raster.width) * raster.height);

		const int pitch = std::abs(bitmap.pitch);
		for (uint32_t row = 0; row < raster.height; ++row)
		{
			const uint8_t* source = bitmap.buffer + static_cast<size_t>(row) * pitch;
			std::copy(source, source + raster.width, raster.coverage.begin() + static_cast<size_t>(row) * raster.width);
		}
	}

	if (hasKerning)
	{
		for (size_t left = 0; left < kCharCount; ++left)
		{
			for (size_t right = 0; right < kCharCount; ++right)
			{
				FT_Vector kerning{};
				const FT_UInt leftIndex = FT_Get_Char_Index(face, static_cast<FT_ULong>(kFirstChar + left));
				const FT_UInt rightIndex = FT_Get_Char_Index(face, static_cast<FT_ULong>(kFirstChar + right));
				if (FT_Get_Kerning(face, leftIndex, rightIndex, FT_KERNING_DEFAULT, &kerning) == 0)
				{
					font->m_kerning[left * kCharCount + right] = static_cast<float>(kerning.x) / 64.0f;
				}
			}
		}
	}

	FT_Done_Face(face);
	FT_Done_FreeType(library);

	// Shelf packing with one pixel of padding between glyphs
	constexpr uint32_t kPadding = 1;
	uint32_t cursorX = kPadding;
	uint32_t cursorY = kPadding;
	uint32_t shelfHeight = 0;

	for (size_t i = 0; i < kCharCount; ++i)
	{
		RasterizedGlyph& raster = bitmaps[i];
		if (raster.height == 0)
		{
			continue;
		}

		if (cursorX + raster.width + kPadding > kAtlasWidth)
		{
			cursorX = kPadding;
			cursorY += shelfHeight + kPadding;
			shelfHeight = 0;
		}

		raster.atlasX = cursorX;
		raster.atlasY = cursorY;
		cursorX += raster.width + kPadding;
		shelfHeight = std::max(shelfHeight, raster.height);
	}

	font->m_atlasHeight = cursorY + shelfHeight + kPadding;
	font->m_atlas.assign(static_cast<size_t>(kAtlasWidth) * font->m_atlasHeight * 4, 0);

	const float invWidth = 1.0f / static_cast<float>(kAtlasWidth);
	const float invHeight = 1.0f / static_cast<float>(font->m_atlasHeight);

	for (size_t i = 0; i < kCharCount; ++i)
	{
		const RasterizedGlyph& raster = bitmaps[i];
		if (raster.height == 0)
		{
			continue;
		}

		for (uint32_t row = 0; row < raster.height; ++row)
		{
			for (uint32_t column = 0; column < raster.width; ++column)
			{
				const size_t texel = (static_cast<size_t>(raster.atlasY + row) * kAtlasWidth + raster.atlasX + column) * 4;
				font->m_atlas[texel + 0] = 255;
				font->m_atlas[texel + 1] = 255;
				font->m_atlas[texel + 2] = 255;
				font->m_atlas[texel + 3] = raster.coverage[static_cast<size_t>(row) * raster.width + column];
			}
		}

		UIGlyph& glyph = font->m_glyphs[i];
		const float left = static_cast<float>(raster.atlasX);
		const float top = static_cast<float>(raster.atlasY);
		const float right = left + static_cast<float>(raster.width);
		const float bottom = top + static_cast<float>(raster.height);

		// V grows upwards in UIBatchBuilder, while atlas row 0 is the top: the bottom edge gets the larger V
		glyph.uvMin = { left * invWidth, bottom * invHeight };
		glyph.uvMax = { right * invWidth, top * invHeight };
	}

	return font;
}

uint32_t OvCore::UI::UIFont::GetPixelSize() const
{
	return m_pixelSize;
}

float OvCore::UI::UIFont::GetAscender() const
{
	return m_ascender;
}

float OvCore::UI::UIFont::GetDescender() const
{
	return m_descender;
}

float OvCore::UI::UIFont::GetLineHeight() const
{
	return m_lineHeight;
}

const OvCore::UI::UIGlyph* OvCore::UI::UIFont::GetGlyph(char p_char) const
{
	if (p_char < kFirstChar || p_char > kLastChar)
	{
		return nullptr;
	}

	return &m_glyphs[ToIndex(p_char)];
}

float OvCore::UI::UIFont::GetKerning(char p_left, char p_right) const
{
	if (p_left < kFirstChar || p_left > kLastChar || p_right < kFirstChar || p_right > kLastChar)
	{
		return 0.0f;
	}

	return m_kerning[ToIndex(p_left) * kCharCount + ToIndex(p_right)];
}

uint32_t OvCore::UI::UIFont::GetAtlasWidth() const
{
	return kAtlasWidth;
}

uint32_t OvCore::UI::UIFont::GetAtlasHeight() const
{
	return m_atlasHeight;
}

const std::vector<uint8_t>& OvCore::UI::UIFont::GetAtlasPixels() const
{
	return m_atlas;
}
