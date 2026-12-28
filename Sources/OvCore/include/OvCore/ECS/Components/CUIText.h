/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>

#include "AComponent.h"

#include <OvCore/UI/UITextLayout.h>
#include <OvUI/Types/Color.h>

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Draws a line or block of text inside a canvas.
	* The text box comes from the owner's CRectTransform. The font is loaded from FontPath at PixelSize.
	* Text is drawn with the font atlas, and it is not drawn when the font cannot be loaded.
	*/
	class CUIText : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CUIText(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		std::string GetTypeName() override;

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		void OnInspector(OvUI::Internal::WidgetContainer& p_root) override;

		/**
		* Sets the text. '\n' starts a new line
		* @param p_text
		*/
		void SetText(const std::string& p_text);

		/**
		* Sets the font file path, relative to the working directory
		* @param p_fontPath
		*/
		void SetFontPath(const std::string& p_fontPath);

		/**
		* Sets the font pixel size, clamped to [1, UIFont::kMaxPixelSize]
		* @param p_pixelSize
		*/
		void SetPixelSize(uint32_t p_pixelSize);

		/**
		* Sets the text color (RGBA)
		* @param p_color
		*/
		void SetColor(const OvUI::Types::Color& p_color);

		/**
		* Sets the horizontal alignment of each line
		* @param p_alignment
		*/
		void SetAlignment(UI::ETextAlignment p_alignment);

		/**
		* Returns the text
		*/
		const std::string& GetText() const;

		/**
		* Returns the font file path
		*/
		const std::string& GetFontPath() const;

		/**
		* Returns the font pixel size
		*/
		uint32_t GetPixelSize() const;

		/**
		* Returns the text color
		*/
		const OvUI::Types::Color& GetColor() const;

		/**
		* Returns the horizontal alignment
		*/
		UI::ETextAlignment GetAlignment() const;

	private:
		std::string m_text;
		std::string m_fontPath;
		uint32_t m_pixelSize = 32;
		OvUI::Types::Color m_color{ 1.0f, 1.0f, 1.0f, 1.0f };
		UI::ETextAlignment m_alignment = UI::ETextAlignment::LEFT;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CUIText>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CUIText";
	};
}
