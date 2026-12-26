/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvRendering/Utils/ShaderUtil.h>

namespace OvRendering::Utils
{
	std::string GetShaderTypeName(Types::EShaderType p_type)
	{
		switch (p_type)
		{
			case Types::EShaderType::VERTEX: return "Vertex";
			case Types::EShaderType::FRAGMENT: return "Fragment";
			default: return "None";
		}
	}
}
