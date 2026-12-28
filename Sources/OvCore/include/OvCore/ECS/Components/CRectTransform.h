/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "AComponent.h"

#include <OvCore/UI/RectLayout.h>

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	class CCanvas;

	/**
	* 2D layout component for UI elements, modeled after Unity's RectTransform.
	* The resolved rectangle is cached and recomputed only when the local layout changes
	* or when the parent rectangle (or the canvas) changes size.
	*/
	class CRectTransform : public AComponent
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CRectTransform(ECS::Actor& p_owner);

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
		* Sets the normalized anchor minimum (bottom-left anchor in the parent)
		* @param p_anchorMin
		*/
		void SetAnchorMin(const OvMaths::FVector2& p_anchorMin);

		/**
		* Sets the normalized anchor maximum (top-right anchor in the parent)
		* @param p_anchorMax
		*/
		void SetAnchorMax(const OvMaths::FVector2& p_anchorMax);

		/**
		* Sets the normalized pivot of the rectangle
		* @param p_pivot
		*/
		void SetPivot(const OvMaths::FVector2& p_pivot);

		/**
		* Sets the position of the pivot relative to the anchors
		* @param p_anchoredPosition
		*/
		void SetAnchoredPosition(const OvMaths::FVector2& p_anchoredPosition);

		/**
		* Sets the size added on top of the anchor region
		* @param p_sizeDelta
		*/
		void SetSizeDelta(const OvMaths::FVector2& p_sizeDelta);

		/**
		* Sets the offsets of the bottom-left and top-right corners relative to the anchors
		* @param p_offsetMin
		* @param p_offsetMax
		*/
		void SetOffsets(const OvMaths::FVector2& p_offsetMin, const OvMaths::FVector2& p_offsetMax);

		/**
		* Sets the local rotation around the pivot, in degrees
		* @param p_degrees
		*/
		void SetLocalRotation(float p_degrees);

		/**
		* Sets the local scale applied around the pivot
		* @param p_scale
		*/
		void SetLocalScale(const OvMaths::FVector2& p_scale);

		/**
		* Returns the layout description
		*/
		const UI::RectSpec& GetSpec() const;

		/**
		* Returns the local rotation in degrees
		*/
		float GetLocalRotation() const;

		/**
		* Returns the local scale
		*/
		const OvMaths::FVector2& GetLocalScale() const;

		/**
		* Returns the rectangle resolved against its parent (or its canvas for root rectangles).
		* The result is cached and recomputed only when required.
		*/
		UI::ResolvedRect GetResolvedRect() const;

		/**
		* Returns the local matrix mapping rectangle-local coordinates into parent space
		*/
		OvMaths::FMatrix4 GetLocalMatrix() const;

		/**
		* Returns the rect transform of the parent actor, or nullptr if the parent has none
		*/
		const CRectTransform* GetParentRect() const;

		/**
		* Returns the canvas this rectangle belongs to (the nearest one up the hierarchy, including the owner), or nullptr
		*/
		const CCanvas* FindCanvas() const;

	private:
		UI::RectSpec m_spec;
		float m_rotationDegrees = 0.0f;
		OvMaths::FVector2 m_scale{ 1.0f, 1.0f };

		// Cache: recomputed only when the local layout version or the parent size changes
		mutable UI::ResolvedRect m_resolved;
		mutable OvMaths::FVector2 m_cachedParentSize{ -1.0f, -1.0f };
		mutable uint64_t m_cachedVersion = 0;
		uint64_t m_layoutVersion = 1;
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CRectTransform>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CRectTransform";
	};
}
