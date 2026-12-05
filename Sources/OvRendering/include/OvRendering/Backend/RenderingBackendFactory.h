/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <memory>

#include <OvRendering/Backend/RenderingBackend.h>

namespace OvRendering::Backend
{
	std::unique_ptr<IRenderingBackend> CreateBackend(Settings::ERenderingBackend p_backendType);
}