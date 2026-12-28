#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <OvMaths/FVector2.h>

namespace OvCore::UI
{
	/**
	* Metrics and atlas location of a rasterized glyph
	*/
	struct UIGlyph
	{
		float advance = 0.0f;				// Pen advance, in pixels
		OvMaths::FVector2 bearing{ 0.0f, 0.0f };	// Bitmap left (x) and top (y, above the baseline), in pixels
		OvMaths::FVector2 size{ 0.0f, 0.0f };		// Bitmap size, in pixels
		OvMaths::FVector2 uvMin{ 0.0f, 0.0f };		// Atlas UV of the bitmap bottom-left corner (see UIFont::GetAtlasPixels)
		OvMaths::FVector2 uvMax{ 0.0f, 0.0f };		// Atlas UV of the bitmap top-right corner
		bool hasBitmap = false;						// False for glyphs without ink, such as spaces
	};

	/**
	* A font rasterized at a fixed pixel size into a CPU-side glyph atlas.
	* Covers printable ASCII (32 to 126). The font file is read once; no FreeType state is kept afterwards.
	*/
	class UIFont
	{
	public:
		static constexpr char kFirstChar = 32;
		static constexpr char kLastChar = 126;
		static constexpr uint32_t kAtlasWidth = 512;
		static constexpr uint32_t kMaxPixelSize = 256;

		/**
		* Loads a TTF/OTF file and rasterizes printable ASCII at the given pixel height.
		* Returns nullptr if the file cannot be read or the size is out of range.
		*/
		static std::unique_ptr<UIFont> Load(const std::string& p_path, uint32_t p_pixelSize);

		UIFont(const UIFont&) = delete;
		UIFont& operator=(const UIFont&) = delete;

		/**
		* Returns the pixel height the font was rasterized at
		*/
		uint32_t GetPixelSize() const;

		/**
		* Returns the distance from the baseline to the top of the line, in pixels
		*/
		float GetAscender() const;

		/**
		* Returns the distance from the baseline to the bottom of the line, in pixels (negative or zero)
		*/
		float GetDescender() const;

		/**
		* Returns the distance between two consecutive baselines, in pixels
		*/
		float GetLineHeight() const;

		/**
		* Returns the glyph of a printable ASCII character, or nullptr if the character is not in the atlas
		*/
		const UIGlyph* GetGlyph(char p_char) const;

		/**
		* Returns the horizontal kerning between two characters, in pixels (0 when unknown)
		*/
		float GetKerning(char p_left, char p_right) const;

		uint32_t GetAtlasWidth() const;
		uint32_t GetAtlasHeight() const;

		/**
		* Returns the atlas as RGBA8, row 0 first: white with glyph coverage in alpha.
		* Glyph bitmaps are stored top-down, so a glyph's bottom edge has the larger V coordinate; UIGlyph UVs follow this.
		*/
		const std::vector<uint8_t>& GetAtlasPixels() const;

	private:
		UIFont() = default;

		static constexpr size_t kCharCount = static_cast<size_t>(kLastChar - kFirstChar + 1);

		static size_t ToIndex(char p_char);

		uint32_t m_pixelSize = 0;
		float m_ascender = 0.0f;
		float m_descender = 0.0f;
		float m_lineHeight = 0.0f;
		uint32_t m_atlasHeight = 0;
		std::array<UIGlyph, kCharCount> m_glyphs{};
		std::array<float, kCharCount * kCharCount> m_kerning{};
		std::vector<uint8_t> m_atlas;
	};
}
