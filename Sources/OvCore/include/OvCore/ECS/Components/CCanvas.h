/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include "AComponent.h"

#include <OvMaths/FVector2.h>

namespace OvCore::ECS { class Actor; }

namespace OvCore::ECS::Components
{
	/**
	* Root of a runtime UI hierarchy, modeled after Unity's Canvas.
	* - ScreenSpaceOverlay: drawn over the scene, sized to the screen
	* - ScreenSpaceCamera: sized to the screen, drawn by the scene camera at a plane distance
	* - WorldSpace: sized to the reference resolution and placed in the world by its transform
	*/
	class CCanvas : public AComponent
	{
	public:
		/**
		* Render mode of the canvas
		*/
		enum class ERenderMode : int
		{
			SCREEN_SPACE_OVERLAY = 0,
			SCREEN_SPACE_CAMERA = 1,
			WORLD_SPACE = 2
		};

		/**
		* Constructor
		* @param p_owner
		*/
		CCanvas(ECS::Actor& p_owner);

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
		* Sets the render mode
		* @param p_mode
		*/
		void SetRenderMode(ERenderMode p_mode);

		/**
		* Sets the reference resolution used by the canvas scaler
		* @param p_resolution
		*/
		void SetReferenceResolution(const OvMaths::FVector2& p_resolution);

		/**
		* Sets how the scaler matches the reference resolution: 0 = width, 1 = height, in between = blend (log space)
		* @param p_match
		*/
		void SetMatchWidthOrHeight(float p_match);

		/**
		* Sets the drawing order between canvases. Higher values are drawn later (on top)
		* @param p_sortingOrder
		*/
		void SetSortingOrder(int p_sortingOrder);

		/**
		* Sets the distance from the camera of the plane used in ScreenSpaceCamera mode
		* @param p_planeDistance
		*/
		void SetPlaneDistance(float p_planeDistance);

		/**
		* Sets how many canvas pixels make one world unit in WorldSpace mode
		* @param p_pixelsPerUnit
		*/
		void SetPixelsPerUnit(float p_pixelsPerUnit);

		/**
		* Sets the current screen (viewport) size in pixels. Called by the UI system every frame
		* @param p_screenSize
		*/
		void SetScreenSize(const OvMaths::FVector2& p_screenSize);

		/**
		* Returns the render mode
		*/
		ERenderMode GetRenderMode() const;

		/**
		* Returns the reference resolution
		*/
		const OvMaths::FVector2& GetReferenceResolution() const;

		/**
		* Returns the width/height match factor
		*/
		float GetMatchWidthOrHeight() const;

		/**
		* Returns the sorting order
		*/
		int GetSortingOrder() const;

		/**
		* Returns the plane distance for ScreenSpaceCamera mode
		*/
		float GetPlaneDistance() const;

		/**
		* Returns the pixels per unit for WorldSpace mode
		*/
		float GetPixelsPerUnit() const;

		/**
		* Returns the current screen size in pixels
		*/
		const OvMaths::FVector2& GetScreenSize() const;

		/**
		* Returns the scale factor applied to canvas units (1 for WorldSpace)
		*/
		float GetScaleFactor() const;

		/**
		* Returns the size of the canvas in canvas units. Root rectangles are resolved against this size
		*/
		OvMaths::FVector2 GetCanvasSize() const;

	private:
		ERenderMode m_renderMode = ERenderMode::SCREEN_SPACE_OVERLAY;
		OvMaths::FVector2 m_referenceResolution{ 1920.0f, 1080.0f };
		float m_matchWidthOrHeight = 0.5f;
		int m_sortingOrder = 0;
		float m_planeDistance = 1.0f;
		float m_pixelsPerUnit = 100.0f;
		OvMaths::FVector2 m_screenSize{ 1920.0f, 1080.0f };
	};

	template<>
	struct ComponentTraits<OvCore::ECS::Components::CCanvas>
	{
		static constexpr std::string_view Name = "class OvCore::ECS::Components::CCanvas";
	};
}
