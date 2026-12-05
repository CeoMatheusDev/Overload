/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/
#pragma once

#include <functional>
#include <span>
#include <OvRendering/Entities/Light.h>

namespace OvCore::Rendering
{
	// The shadow shader has one map. Both rendering and binding must select
	// the same first supported light, regardless of unsupported lights in front.
	inline OvRendering::Entities::Light* SelectShadowLight(
		std::span<const std::reference_wrapper<OvRendering::Entities::Light>> lights)
	{
		for (const auto lightRef : lights)
		{
			auto& light = lightRef.get();
			if (light.castShadows && light.type == OvRendering::Settings::ELightType::DIRECTIONAL)
				return &light;
		}
		return nullptr;
	}
}
