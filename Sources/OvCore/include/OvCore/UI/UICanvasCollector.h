/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include <OvCore/UI/UIBatch.h>

namespace OvCore::ECS { class Actor; }

namespace OvCore::UI
{
	class UIFont;

	/**
	* A font resolved for drawing: the font itself, and the atlas texture identity for UIQuad::textureKey
	*/
	struct UIFontHandle
	{
		const UIFont* font = nullptr;
		uint64_t textureKey = 0;
	};

	/**
	* Resolves a font path and pixel size to a font. A null font means that the text is skipped
	*/
	using UIFontResolver = std::function<UIFontHandle(const std::string& p_path, uint32_t p_pixelSize)>;

	/**
	* Builds the UI frame of one canvas: resolves the canvas size, then appends, for every active actor of the
	* canvas hierarchy (depth-first, in child order, which is also the draw order), a quad for its CUIImage and the
	* glyph quads of its CUIText. Text needs p_resolveFont; without it, text is skipped.
	* Each quad's transform is the product of the local matrices of its rect ancestors up to the canvas,
	* so nested rectangles are positioned relative to their parents.
	* Ancestors without a CRectTransform contribute nothing to the transform.
	* @param p_canvasActor Actor owning a CCanvas (and normally a CRectTransform). Does nothing otherwise
	* @param p_builder Builder receiving the frame; Begin() is called on it
	* @param p_resolveFont Resolves the fonts used by CUIText
	*/
	void BuildCanvasFrame(ECS::Actor& p_canvasActor, UIBatchBuilder& p_builder, const UIFontResolver& p_resolveFont = {});
}
