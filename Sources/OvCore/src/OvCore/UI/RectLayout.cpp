/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvCore/UI/RectLayout.h"

#include <OvMaths/FVector3.h>

#include <algorithm>

using namespace OvMaths;

namespace OvCore::UI
{
	FVector2 ResolvedRect::Max() const
	{
		return min + size;
	}

	bool ResolvedRect::Contains(const FVector2& p_point) const
	{
		const FVector2 maxPoint = Max();
		return p_point.x >= min.x && p_point.x <= maxPoint.x && p_point.y >= min.y && p_point.y <= maxPoint.y;
	}

	namespace RectLayout
	{
		FVector2 ComputeOffsetMin(const RectSpec& p_spec)
		{
			// Same formulation as Unity: offsetMin = anchoredPosition - Scale(sizeDelta, pivot)
			return p_spec.anchoredPosition - FVector2(p_spec.pivot.x * p_spec.sizeDelta.x, p_spec.pivot.y * p_spec.sizeDelta.y);
		}

		FVector2 ComputeOffsetMax(const RectSpec& p_spec)
		{
			return ComputeOffsetMin(p_spec) + p_spec.sizeDelta;
		}

		void SetOffsets(RectSpec& p_spec, const FVector2& p_offsetMin, const FVector2& p_offsetMax)
		{
			// Inverse of ComputeOffsetMin/Max: sizeDelta = offsetMax - offsetMin, anchoredPosition = offsetMin + pivot * sizeDelta
			p_spec.sizeDelta = p_offsetMax - p_offsetMin;
			p_spec.anchoredPosition = p_offsetMin + FVector2(p_spec.pivot.x * p_spec.sizeDelta.x, p_spec.pivot.y * p_spec.sizeDelta.y);
		}

		ResolvedRect Resolve(const RectSpec& p_spec, const FVector2& p_parentSize)
		{
			const FVector2 offsetMin = ComputeOffsetMin(p_spec);
			const FVector2 offsetMax = ComputeOffsetMax(p_spec);

			const FVector2 minCorner{
				p_spec.anchorMin.x * p_parentSize.x + offsetMin.x,
				p_spec.anchorMin.y * p_parentSize.y + offsetMin.y
			};

			const FVector2 maxCorner{
				p_spec.anchorMax.x * p_parentSize.x + offsetMax.x,
				p_spec.anchorMax.y * p_parentSize.y + offsetMax.y
			};

			ResolvedRect result;
			result.min = minCorner;
			// Negative sizes are clamped to zero: an inverted rectangle has no drawable area
			result.size = FVector2(
				std::max(0.0f, maxCorner.x - minCorner.x),
				std::max(0.0f, maxCorner.y - minCorner.y)
			);
			return result;
		}

		FMatrix4 BuildLocalMatrix(
			const ResolvedRect& p_resolved,
			const FVector2& p_pivot,
			float p_rotationRadians,
			const FVector2& p_scale
		)
		{
			// Local space: (0..w, 0..h). Pivot point moves to the origin, then scale and rotation,
			// then the pivot is placed at its resolved position inside the parent.
			const FVector2 pivotOffset{ p_pivot.x * p_resolved.size.x, p_pivot.y * p_resolved.size.y };
			const FVector2 pivotWorld = p_resolved.min + pivotOffset;

			const FMatrix4 toPivotOrigin = FMatrix4::Translation(FVector3(-pivotOffset.x, -pivotOffset.y, 0.0f));
			const FMatrix4 scale = FMatrix4::Scaling(FVector3(p_scale.x, p_scale.y, 1.0f));
			const FMatrix4 rotation = FMatrix4::RotationOnAxisZ(p_rotationRadians);
			const FMatrix4 toParent = FMatrix4::Translation(FVector3(pivotWorld.x, pivotWorld.y, 0.0f));

			// Column-vector convention: rightmost matrix is applied first
			return toParent * rotation * scale * toPivotOrigin;
		}
	}
}
