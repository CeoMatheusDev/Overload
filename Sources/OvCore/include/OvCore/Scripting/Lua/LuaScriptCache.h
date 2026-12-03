/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <sol/sol.hpp>

namespace OvCore::Scripting
{
	// Cache compiled chunks, not returned tables: executing the chunk for every
	// behaviour keeps its Lua state independent. Destroy before the Lua state.
	class LuaScriptCache
	{
	public:
		sol::table Load(sol::state& p_state, const std::string& p_path, std::string& p_error);

	private:
		struct Entry
		{
			std::filesystem::file_time_type modified;
			std::uintmax_t size;
			sol::protected_function chunk;
		};
		std::unordered_map<std::string, Entry> m_entries;
	};
}
