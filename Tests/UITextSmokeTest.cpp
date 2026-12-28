/*
* Headless checks for the UI text pipeline: UIFont (FreeType glyph atlas) and UITextLayout (glyph quads).
* No GPU context is needed: the atlas is produced on the CPU.
*
* Build and run from the repository root (same include and library setup as UICanvasSmokeTest.cpp):
*   clang++ -std=c++20 -O1 -g -fsanitize=undefined <include dirs> Tests/UITextSmokeTest.cpp -o ui_text_smoke_test \
*       <OvCore and dependency libraries, including freetype> -lpthread -ldl -lm
*   ./ui_text_smoke_test
*/

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <OvCore/UI/UIFont.h>
#include <OvCore/UI/UITextLayout.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static bool Near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

static const char* kFontPath = "Resources/Engine/Fonts/Roboto-Regular.ttf";

static void TestLoading()
{
	CHECK(OvCore::UI::UIFont::Load("does/not/exist.ttf", 32) == nullptr);
	CHECK(OvCore::UI::UIFont::Load(kFontPath, 0) == nullptr);
	CHECK(OvCore::UI::UIFont::Load(kFontPath, OvCore::UI::UIFont::kMaxPixelSize + 1) == nullptr);

	auto font = OvCore::UI::UIFont::Load(kFontPath, 32);
	CHECK(font != nullptr);
	if (!font) return;

	CHECK(font->GetPixelSize() == 32);
	CHECK(font->GetAscender() > 0.0f);
	CHECK(font->GetDescender() <= 0.0f);
	CHECK(font->GetLineHeight() >= font->GetAscender() - font->GetDescender() - 1.0f);
	CHECK(font->GetAtlasWidth() == OvCore::UI::UIFont::kAtlasWidth);
	CHECK(font->GetAtlasPixels().size() == static_cast<size_t>(font->GetAtlasWidth()) * font->GetAtlasHeight() * 4);

	// Visible ink is present in the atlas alpha channel
	bool anyInk = false;
	for (size_t i = 3; i < font->GetAtlasPixels().size(); i += 4) anyInk |= font->GetAtlasPixels()[i] > 0;
	CHECK(anyInk);

	const auto* a = font->GetGlyph('A');
	CHECK(a && a->hasBitmap && a->size.x > 0.0f && a->size.y > 0.0f && a->advance > 0.0f);
	CHECK(a && a->uvMin.x >= 0.0f && a->uvMax.x <= 1.0f && a->uvMin.y <= 1.0f && a->uvMax.y >= 0.0f);
	// V is flipped: the bottom edge has the larger V
	CHECK(a && a->uvMin.y > a->uvMax.y);

	const auto* space = font->GetGlyph(' ');
	CHECK(space && !space->hasBitmap && space->advance > 0.0f);

	CHECK(font->GetGlyph(static_cast<char>(7)) == nullptr);
	CHECK(font->GetGlyph(static_cast<char>(200)) == nullptr);
}

static void TestLayout()
{
	auto font = OvCore::UI::UIFont::Load(kFontPath, 32);
	if (!font) { CHECK(false); return; }

	const OvMaths::FVector2 box{ 400.0f, 100.0f };
	const uint32_t color = 0xFF00FF00u;
	const uint64_t key = 42;

	CHECK(OvCore::UI::UITextLayout::Build(*font, "", box, OvCore::UI::ETextAlignment::LEFT, color, key).empty());
	CHECK(OvCore::UI::UITextLayout::Build(*font, "   ", box, OvCore::UI::ETextAlignment::LEFT, color, key).empty());

	auto quads = OvCore::UI::UITextLayout::Build(*font, "AB", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	CHECK(quads.size() == 2);
	if (quads.size() == 2)
	{
		CHECK(quads[0].rect.min.x < quads[1].rect.min.x);
		CHECK(quads[0].color == color && quads[1].color == color);
		CHECK(quads[0].textureKey == key);
		// Same baseline for both glyphs of one line
		// Baseline = bottom + (size - bearing): equal for both glyphs of one line
		const float baselineA = quads[0].rect.min.y + quads[0].rect.size.y - font->GetGlyph('A')->bearing.y;
		const float baselineB = quads[1].rect.min.y + quads[1].rect.size.y - font->GetGlyph('B')->bearing.y;
		CHECK(Near(baselineA, baselineB, 1e-2f));
	}

	// Spaces take room but produce no quad
	auto spaced = OvCore::UI::UITextLayout::Build(*font, "A A", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	CHECK(spaced.size() == 2);
	if (spaced.size() == 2)
	{
		const float gap = spaced[1].rect.min.x - spaced[0].rect.min.x;
		CHECK(gap > font->GetGlyph('A')->advance);
	}

	// Lines: the second line sits lower than the first
	auto lines = OvCore::UI::UITextLayout::Build(*font, "A\nA", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	CHECK(lines.size() == 2);
	if (lines.size() == 2)
	{
		CHECK(lines[1].rect.min.y < lines[0].rect.min.y);
		CHECK(Near(lines[0].rect.min.y - lines[1].rect.min.y, font->GetLineHeight(), 1e-2f));
	}

	// First line sits at the top of the box
	auto top = OvCore::UI::UITextLayout::Build(*font, "A", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	CHECK(top.size() == 1);
	if (top.size() == 1)
	{
		const float glyphTop = top[0].rect.min.y + top[0].rect.size.y;
		CHECK(glyphTop <= box.y + 1e-3f && glyphTop > box.y - font->GetLineHeight());
	}

	// Alignment shifts the whole line inside the box
	const std::string line = "AAA";
	const float lineWidth = OvCore::UI::UITextLayout::MeasureLine(*font, line);
	CHECK(Near(lineWidth, 3.0f * font->GetGlyph('A')->advance, 1e-2f));

	auto left = OvCore::UI::UITextLayout::Build(*font, line, box, OvCore::UI::ETextAlignment::LEFT, color, key);
	auto center = OvCore::UI::UITextLayout::Build(*font, line, box, OvCore::UI::ETextAlignment::CENTER, color, key);
	auto right = OvCore::UI::UITextLayout::Build(*font, line, box, OvCore::UI::ETextAlignment::RIGHT, color, key);
	CHECK(left.size() == 3 && center.size() == 3 && right.size() == 3);
	if (left.size() == 3 && center.size() == 3 && right.size() == 3)
	{
		CHECK(Near(center[0].rect.min.x - left[0].rect.min.x, (box.x - lineWidth) * 0.5f, 1e-2f));
		CHECK(Near(right[0].rect.min.x - left[0].rect.min.x, box.x - lineWidth, 1e-2f));
	}

	// Kerning changes the measured width of a pair
	const float kern = font->GetKerning('A', 'V');
	CHECK(Near(OvCore::UI::UITextLayout::MeasureLine(*font, "AV"), font->GetGlyph('A')->advance + font->GetGlyph('V')->advance + kern, 1e-2f));

	// Non-ASCII characters are replaced by '?'
	auto replaced = OvCore::UI::UITextLayout::Build(*font, "\x01", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	auto question = OvCore::UI::UITextLayout::Build(*font, "?", box, OvCore::UI::ETextAlignment::LEFT, color, key);
	CHECK(replaced.size() == question.size());
}

int main()
{
	TestLoading();
	TestLayout();

	std::printf("%d/%d checks passed\n", g_checks - g_failures, g_checks);
	return g_failures == 0 ? 0 : 1;
}
