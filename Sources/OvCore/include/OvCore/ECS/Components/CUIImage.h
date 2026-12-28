/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "AComponent.h"

#include <OvUI/Types/Color.h>

namespace OvRendering::Resources { class Texture; }

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Draws a colored, optionally textured rectangle inside a canvas.
	* The rectangle comes from the owner's CRectTransform. The image fills that rectangle (full UV range).
	*/
	class CUIImage : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CUIImage(ECS::Actor& p_owner);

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
		* Sets the tint color (RGBA)
		* @param p_color
		*/
		void SetColor(const OvUI::Types::Color& p_color);

		/**
		* Sets the texture (nullptr draws a plain colored rectangle)
		* @param p_texture
		*/
		void SetTexture(OvRendering::Resources::Texture* p_texture);

		/**
		* Sets whether pointer events can hit this image
		* @param p_raycastTarget
		*/
		void SetRaycastTarget(bool p_raycastTarget);

		/**
		* Returns the tint color
		*/
		const OvUI::Types::Color& GetColor() const;

		/**
		* Returns the texture, or nullptr
		*/
		OvRendering::Resources::Texture* GetTexture() const;

		/**
		* Returns true if pointer events can hit this image
		*/
		bool IsRaycastTarget() const;

	private:
		OvUI::Types::Color m_color{ 1.0f, 1.0f, 1.0f, 1.0f };
		OvRendering::Resources::Texture* m_texture = nullptr;
		bool m_raycastTarget = true;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CUIImage>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CUIImage";
	};
}
