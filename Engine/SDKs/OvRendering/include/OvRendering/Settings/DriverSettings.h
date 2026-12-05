/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <optional>

#include "OvRendering/Data/PipelineState.h"
#include "OvRendering/Settings/ERenderingBackend.h"

namespace OvRendering::Settings
{
	/**
	* Settings that are sent to the driver at construction
	*/
	struct DriverSettings
	{
		ERenderingBackend backend = ERenderingBackend::AUTO;
		bool debugMode = false;
		std::optional<OvRendering::Data::PipelineState> defaultPipelineState = std::nullopt;
	};
}