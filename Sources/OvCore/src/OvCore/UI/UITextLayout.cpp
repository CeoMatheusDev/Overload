#include <OvCore/UI/UITextLayout.h>

namespace
{
	char ResolveCharacter(const OvCore::UI::UIFont& p_font, char p_char)
	{
		return p_font.GetGlyph(p_char) ? p_char : '?';
	}
}

float OvCore::UI::UITextLayout::MeasureLine(const UIFont& p_font, const std::string& p_line)
{
	float width = 0.0f;
	char previous = 0;

	for (char character : p_line)
	{
		const char resolved = ResolveCharacter(p_font, character);
		const UIGlyph* glyph = p_font.GetGlyph(resolved);
		if (!glyph)
		{
			continue;
		}

		if (previous != 0)
		{
			width += p_font.GetKerning(previous, resolved);
		}

		width += glyph->advance;
		previous = resolved;
	}

	return width;
}

std::vector<OvCore::UI::UIQuad> OvCore::UI::UITextLayout::Build(
	const UIFont& p_font,
	const std::string& p_text,
	const OvMaths::FVector2& p_boxSize,
	ETextAlignment p_alignment,
	uint32_t p_color,
	uint64_t p_textureKey
)
{
	std::vector<UIQuad> quads;
	quads.reserve(p_text.size());

	float baseline = p_boxSize.y - p_font.GetAscender();
	size_t lineStart = 0;

	while (lineStart <= p_text.size())
	{
		size_t lineEnd = p_text.find('\n', lineStart);
		if (lineEnd == std::string::npos)
		{
			lineEnd = p_text.size();
		}

		const std::string line = p_text.substr(lineStart, lineEnd - lineStart);
		const float lineWidth = MeasureLine(p_font, line);

		float penX = 0.0f;
		switch (p_alignment)
		{
		case ETextAlignment::CENTER: penX = (p_boxSize.x - lineWidth) * 0.5f; break;
		case ETextAlignment::RIGHT:  penX = p_boxSize.x - lineWidth; break;
		case ETextAlignment::LEFT:   penX = 0.0f; break;
		}

		char previous = 0;
		for (char character : line)
		{
			const char resolved = ResolveCharacter(p_font, character);
			const UIGlyph* glyph = p_font.GetGlyph(resolved);
			if (!glyph)
			{
				continue;
			}

			if (previous != 0)
			{
				penX += p_font.GetKerning(previous, resolved);
			}

			if (glyph->hasBitmap)
			{
				UIQuad quad;
				// The bitmap top sits `bearing.y` above the baseline; its bottom is `size.y - bearing.y` below the top
				quad.rect.min = { penX + glyph->bearing.x, baseline + glyph->bearing.y - glyph->size.y };
				quad.rect.size = glyph->size;
				quad.uvMin = glyph->uvMin;
				quad.uvMax = glyph->uvMax;
				quad.color = p_color;
				quad.textureKey = p_textureKey;
				quads.push_back(quad);
			}

			penX += glyph->advance;
			previous = resolved;
		}

		baseline -= p_font.GetLineHeight();
		lineStart = lineEnd + 1;
	}

	return quads;
}
