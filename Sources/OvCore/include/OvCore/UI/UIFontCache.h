/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include <baregl/Texture.h>

#include <OvCore/UI/UIFont.h>

namespace OvCore::UI
{
	/**
	* Loads fonts by path and pixel size, and uploads their atlases to the GPU once.
	* Entries are kept for the lifetime of the cache. Requires a current GL context, so it is owned by the renderer.
	*/
	class UIFontCache
	{
	public:
		/**
		* Result of a lookup: the font, and the atlas texture identity to use in UIQuad::textureKey
		*/
		struct Entry
		{
			const UIFont* font = nullptr;
			uint64_t textureKey = 0;
		};

		/**
		* Returns the font for a path and size, loading and uploading it on first use.
		* A font that cannot be loaded is remembered and reported as nullptr without retrying the file.
		*/
		Entry Resolve(const std::string& p_path, uint32_t p_pixelSize);

	private:
		struct Stored
		{
			std::unique_ptr<UIFont> font;
			std::unique_ptr<baregl::Texture> texture;
		};

		std::map<std::pair<std::string, uint32_t>, Stored> m_entries;
	};
}
