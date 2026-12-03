/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>

namespace OvTools::Utils
{
	// Quote one POSIX shell argument, including embedded apostrophes. Never use
	// this for a whole command line: the command itself must remain separate.
	inline std::string QuoteShellArgument(std::string_view p_argument)
	{
		std::string result = "'";
		for (char c : p_argument)
		{
			if (c == '\'') result += "'\\''";
			else result += c;
		}
		return result + "'";
	}
}
