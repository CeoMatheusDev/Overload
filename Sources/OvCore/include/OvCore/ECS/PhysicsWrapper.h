/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <optional>
#include <vector>

#include <OvPhysics/Entities/RaycastHit.h>

#include <OvMaths/FVector3.h>

#include "OvCore/ECS/Components/CPhysicalObject.h"

namespace OvCore::ECS
{
	/**
	* Simple class that contains wrappers for OvPhysics in an ECS style
	*/
	class PhysicsWrapper
	{
	public:
		/**
		* Simple data structure that wraps the physics RaycastHit with physics components.
		* ResultObjects is sorted by ascending distance from the cast origin.
		*/
		struct RaycastHit
		{
			Components::CPhysicalObject* FirstResultObject = nullptr;
			std::vector<Components::CPhysicalObject*> ResultObjects;

			/* World-space hit point of the closest hit */
			OvMaths::FVector3 HitPoint = OvMaths::FVector3::Zero;

			/* World-space hit normal of the closest hit */
			OvMaths::FVector3 HitNormal = OvMaths::FVector3::Zero;

			/* Distance from the cast origin to the closest hit (world units).
			 * For SphereCast, this is the distance travelled by the cast center. */
			float HitDistance = 0.f;
		};

		/* Casts a ray against all Physical Object in the Scene and returns information on what was hit.
		 * p_direction is normalized internally, p_distance is in world units.
		 * @param p_origin
		 * @param p_direction
		 * @param p_distance
		 * @param p_filterMask Collision group mask (-1 = all groups)
		 */
		static std::optional<RaycastHit> Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance, int p_filterMask = -1);

		/* Casts a sphere against all Physical Object in the Scene and returns information on what was hit
		 * @param p_origin
		 * @param p_direction
		 * @param p_radius
		 * @param p_distance
		 * @param p_filterMask Collision group mask (-1 = all groups)
		 */
		static std::optional<RaycastHit> SphereCast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_radius, float p_distance, int p_filterMask = -1);

		/* Returns every scene physical component overlapping a sphere
		 * @param p_center
		 * @param p_radius
		 * @param p_filterMask Collision group mask (-1 = all groups)
		 */
		static std::vector<Components::CPhysicalObject*> OverlapSphere(OvMaths::FVector3 p_center, float p_radius, int p_filterMask = -1);
	};
}
