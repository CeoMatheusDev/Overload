/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <OvMaths/FMatrix4.h>
#include <OvMaths/FVector2.h>

namespace OvCore::UI
{
	/**
	* Layout description of a 2D rectangle, relative to its parent.
	* Mirrors the properties exposed by Unity's RectTransform:
	* - anchors define the parent-relative region the rectangle is attached to (0..1 on both axes)
	* - pivot is the normalized origin of the rectangle (rotation and scale happen around it)
	* - anchoredPosition is the pivot position offset from the anchor region
	* - sizeDelta is the size added on top of the anchor region size
	*/
	struct RectSpec
	{
		OvMaths::FVector2 anchorMin{ 0.5f, 0.5f };
		OvMaths::FVector2 anchorMax{ 0.5f, 0.5f };
		OvMaths::FVector2 pivot{ 0.5f, 0.5f };
		OvMaths::FVector2 anchoredPosition{ 0.0f, 0.0f };
		OvMaths::FVector2 sizeDelta{ 100.0f, 100.0f };
	};

	/**
	* Rectangle resolved against a parent rectangle. Position is the bottom-left corner in parent space.
	*/
	struct ResolvedRect
	{
		OvMaths::FVector2 min{ 0.0f, 0.0f };
		OvMaths::FVector2 size{ 0.0f, 0.0f };

		/**
		* Returns the top-right corner of the rectangle
		*/
		OvMaths::FVector2 Max() const;

		/**
		* Returns true if the given point (in the same space) lies inside the rectangle (borders included)
		* @param p_point
		*/
		bool Contains(const OvMaths::FVector2& p_point) const;
	};

	/**
	* Pure layout functions. They have no dependency on the ECS, which makes them testable in isolation.
	*/
	namespace RectLayout
	{
		/**
		* Offset of the bottom-left corner relative to the anchor region (Unity's offsetMin)
		* @param p_spec
		*/
		OvMaths::FVector2 ComputeOffsetMin(const RectSpec& p_spec);

		/**
		* Offset of the top-right corner relative to the anchor region (Unity's offsetMax)
		* @param p_spec
		*/
		OvMaths::FVector2 ComputeOffsetMax(const RectSpec& p_spec);

		/**
		* Rewrites anchoredPosition and sizeDelta so that offsetMin and offsetMax match the given values.
		* Anchors and pivot are left untouched.
		* @param p_spec
		* @param p_offsetMin
		* @param p_offsetMax
		*/
		void SetOffsets(RectSpec& p_spec, const OvMaths::FVector2& p_offsetMin, const OvMaths::FVector2& p_offsetMax);

		/**
		* Resolves the rectangle against a parent of the given size (parent origin is (0, 0)).
		* Per axis: min = anchorMin * parentSize + offsetMin, max = anchorMax * parentSize + offsetMax
		* @param p_spec
		* @param p_parentSize
		*/
		ResolvedRect Resolve(const RectSpec& p_spec, const OvMaths::FVector2& p_parentSize);

		/**
		* Builds the matrix mapping rectangle-local coordinates (0..width, 0..height) into parent space.
		* The rotation (radians, around Z) and the scale are applied around the pivot.
		* @param p_resolved
		* @param p_pivot
		* @param p_rotationRadians
		* @param p_scale
		*/
		OvMaths::FMatrix4 BuildLocalMatrix(
			const ResolvedRect& p_resolved,
			const OvMaths::FVector2& p_pivot,
			float p_rotationRadians,
			const OvMaths::FVector2& p_scale
		);
	}
}
