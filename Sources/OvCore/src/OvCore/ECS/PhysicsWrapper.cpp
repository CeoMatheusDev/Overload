/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvCore/ECS/PhysicsWrapper.h"

#include "OvCore/Global/ServiceLocator.h"

#include <OvPhysics/Core/PhysicsEngine.h>

namespace
{
	using namespace OvCore::ECS;

	/* Maps an OvPhysics object to its ECS component, returning nullptr when
	 * the object is not backed by one (standalone OvPhysics usage): the
	 * previous implementation dereferenced the user data unconditionally
	 * and threw std::bad_any_cast in that case. */
	Components::CPhysicalObject* ToComponent(OvPhysics::Entities::PhysicalObject* p_object)
	{
		if (!p_object || !p_object->HasUserData<std::reference_wrapper<Components::CPhysicalObject>>())
			return nullptr;

		try
		{
			return std::addressof(p_object->GetUserData<std::reference_wrapper<Components::CPhysicalObject>>().get());
		}
		catch (const std::bad_any_cast&)
		{
			return nullptr;
		}
	}

	std::optional<PhysicsWrapper::RaycastHit> ConvertHit(const std::optional<OvPhysics::Entities::RaycastHit>& p_hit)
	{
		if (!p_hit.has_value())
			return {};

		PhysicsWrapper::RaycastHit result;
		result.HitPoint = p_hit->HitPoint;
		result.HitNormal = p_hit->HitNormal;
		result.HitDistance = p_hit->HitDistance;

		for (auto* object : p_hit->ResultObjects)
		{
			if (auto* component = ToComponent(object))
				result.ResultObjects.push_back(component);
		}

		result.FirstResultObject = result.ResultObjects.empty() ? nullptr : result.ResultObjects.front();

		/* Hits concerning only non-ECS objects are reported as misses:
		 * there is no component to hand back to ECS callers. */
		if (!result.FirstResultObject)
			return {};

		return result;
	}
}

std::optional<OvCore::ECS::PhysicsWrapper::RaycastHit> OvCore::ECS::PhysicsWrapper::Raycast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_distance, int p_filterMask)
{
	return ConvertHit(OVSERVICE(OvPhysics::Core::PhysicsEngine).Raycast(p_origin, p_direction, p_distance, p_filterMask));
}

std::optional<OvCore::ECS::PhysicsWrapper::RaycastHit> OvCore::ECS::PhysicsWrapper::SphereCast(OvMaths::FVector3 p_origin, OvMaths::FVector3 p_direction, float p_radius, float p_distance, int p_filterMask)
{
	return ConvertHit(OVSERVICE(OvPhysics::Core::PhysicsEngine).SphereCast(p_origin, p_direction, p_radius, p_distance, p_filterMask));
}

std::vector<OvCore::ECS::Components::CPhysicalObject*> OvCore::ECS::PhysicsWrapper::OverlapSphere(OvMaths::FVector3 p_center, float p_radius, int p_filterMask)
{
	std::vector<Components::CPhysicalObject*> result;

	for (auto* object : OVSERVICE(OvPhysics::Core::PhysicsEngine).OverlapSphere(p_center, p_radius, p_filterMask))
	{
		if (auto* component = ToComponent(object))
			result.push_back(component);
	}

	return result;
}
