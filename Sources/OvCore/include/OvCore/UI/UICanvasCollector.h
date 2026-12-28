/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvCore/UI/UIBatch.h>

namespace OvCore::ECS { class Actor; }

namespace OvCore::UI
{
	/**
	* Builds the UI frame of one canvas: resolves the canvas size, then appends a quad for every active
	* CUIImage found in the canvas hierarchy (depth-first, in child order, which is also the draw order).
	* Each quad's transform is the product of the local matrices of its rect ancestors up to the canvas,
	* so nested rectangles are positioned relative to their parents.
	* Ancestors without a CRectTransform contribute nothing to the transform.
	* @param p_canvasActor Actor owning a CCanvas (and normally a CRectTransform). Does nothing otherwise
	* @param p_builder Builder receiving the frame; Begin() is called on it
	*/
	void BuildCanvasFrame(ECS::Actor& p_canvasActor, UIBatchBuilder& p_builder);
}
