#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <OvCore/UI/UIBatch.h>
#include <OvCore/UI/UIFont.h>

namespace OvCore::UI
{
	enum class ETextAlignment
	{
		LEFT,
		CENTER,
		RIGHT
	};

	/**
	* Turns text into one quad per visible glyph, using a UIFont atlas
	*/
	class UITextLayout
	{
	public:
		/**
		* Builds the quads of a text block.
		* Quads are in the local space of a box of p_boxSize, whose origin is the bottom-left corner: the first line
		* sits at the top of the box and each line is aligned horizontally inside the box width. Lines are split on '\n'.
		* Characters outside printable ASCII are drawn as '?'. Text is not wrapped and may overflow the box.
		* @param p_font The font providing glyphs, kerning and line metrics
		* @param p_text The text to lay out
		* @param p_boxSize The size of the box the text is aligned in
		* @param p_alignment Horizontal alignment of each line
		* @param p_color Packed RGBA8 color of every glyph
		* @param p_textureKey Texture identity of the atlas, as expected by UIQuad::textureKey
		*/
		static std::vector<UIQuad> Build(
			const UIFont& p_font,
			const std::string& p_text,
			const OvMaths::FVector2& p_boxSize,
			ETextAlignment p_alignment,
			uint32_t p_color,
			uint64_t p_textureKey
		);

		/**
		* Returns the width of a single line, in pixels, including advances and kerning
		*/
		static float MeasureLine(const UIFont& p_font, const std::string& p_line);
	};
}
