/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <optional>
#include <utility>

namespace OvEditor::Utils
{
	// Convert top-left-oriented view coordinates to a framebuffer pixel.
	inline std::optional<std::pair<uint32_t, uint32_t>> PickingCoordinates(
		float x, float y, uint32_t width, uint32_t height)
	{
		// This also rejects NaN before converting to unsigned integers.
		if (!(x >= 0.f && y >= 0.f && x < width && y < height))
			return std::nullopt;

		return std::pair{static_cast<uint32_t>(x), height - 1u - static_cast<uint32_t>(y)};
	}
}
