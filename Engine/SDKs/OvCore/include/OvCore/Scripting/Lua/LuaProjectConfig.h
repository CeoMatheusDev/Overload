/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once
#include <string>
#include <string_view>

namespace OvCore::Scripting
{
	// JSON strings must escape quotes, backslashes and control characters even
	// when a path is represented with forward slashes.
	inline std::string EscapeJsonString(std::string_view p_value)
	{
		constexpr char hex[] = "0123456789abcdef";
		std::string result;
		result.reserve(p_value.size());
		for (unsigned char c : p_value)
		{
			if (c == '"' || c == '\\')
			{
				result += '\\';
				result += static_cast<char>(c);
			}
			else if (c < 0x20)
			{
				result += "\\u00";
				result += hex[c >> 4];
				result += hex[c & 0x0f];
			}
			else result += static_cast<char>(c);
		}
		return result;
	}
}
