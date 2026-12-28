/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vector>

#include <OvMaths/FVector3.h>
#include <OvPhysics/Entities/PhysicalObject.h>

namespace OvPhysics::Entities
{
	/**
	* Data structure that holds raycast (and sphere-cast) hit information.
	* ResultObjects is sorted by ascending distance from the cast origin.
	*/
	struct RaycastHit
	{
		Entities::PhysicalObject* FirstResultObject = nullptr;
		std::vector<Entities::PhysicalObject*> ResultObjects;

		/* World-space hit point of the closest hit */
		OvMaths::FVector3 HitPoint = OvMaths::FVector3::Zero;

		/* World-space hit normal of the closest hit */
		OvMaths::FVector3 HitNormal = OvMaths::FVector3::Zero;

		/* Distance from the cast origin to HitPoint (world units) */
		float HitDistance = 0.f;
	};
}
