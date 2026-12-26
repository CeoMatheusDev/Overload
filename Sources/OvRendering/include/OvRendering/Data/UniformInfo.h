/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <any>
#include <optional>
#include <string>

#include <OvRendering/Types/EUniformType.h>

namespace OvRendering::Data
{
	/**
	* Structure that represents a uniform in a shader program (replacement
	* for the former baregl::UniformInfo).
	*/
	struct UniformInfo
	{
		Types::EUniformType type = Types::EUniformType::FLOAT;
		std::string name;
		std::any value;

		/**
		* Byte offset of the uniform inside the material uniform buffer
		* (non-sampler uniforms only).
		*/
		uint32_t offset = 0;

		/**
		* Descriptor binding index (sampler uniforms only).
		*/
		uint32_t binding = 0;

		/**
		* Returns true if the uniform is a sampler (texture) uniform
		*/
		bool IsSampler() const
		{
			return type == Types::EUniformType::SAMPLER_2D || type == Types::EUniformType::SAMPLER_CUBE;
		}

		/**
		* Returns true if the uniform is not a sampler
		*/
		bool IsNotSampler() const
		{
			return !IsSampler();
		}
	};
}
