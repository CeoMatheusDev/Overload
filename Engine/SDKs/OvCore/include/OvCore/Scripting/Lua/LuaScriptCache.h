/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <unordered_map>

#include <lua.h>

namespace OvCore::Scripting
{
	/**
	* Caches compiled Luau bytecode, not returned tables: executing the chunk for
	* every behaviour keeps each script instance independent.
	*/
	class LuaScriptCache
	{
	public:
		/**
		* Loads, compiles and executes a script, returning a registry reference to
		* the table it returns. Returns LUA_NOREF on failure.
		*/
		int Load(lua_State* p_state, const std::string& p_path, std::string& p_error);

	private:
		struct Entry
		{
			std::string contents;
			std::string bytecode;
		};

		std::unordered_map<std::string, Entry> m_entries;
	};
}
