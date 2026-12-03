/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptCache.h>

#include <fstream>
#include <iterator>

sol::table OvCore::Scripting::LuaScriptCache::Load(sol::state& p_state, const std::string& p_path, std::string& p_error)
{
	p_error.clear();
	std::ifstream input(p_path, std::ios::binary);
	if (!input)
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "'";
		return {};
	}
	std::string contents{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
	if (input.bad())
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "'";
		return {};
	}

	auto found = m_entries.find(p_path);
	if (found == m_entries.end() || found->second.contents != contents)
	{
		m_entries.erase(p_path);
		// load_file retains Lua's handling of BOMs, shebangs and binary chunks.
		auto loaded = p_state.load_file(p_path);
		if (!loaded.valid())
		{
			sol::error error = loaded;
			p_error = error.what();
			return {};
		}
		sol::protected_function chunk = loaded;
		found = m_entries.emplace(p_path, Entry{std::move(contents), std::move(chunk)}).first;
	}

	auto result = found->second.chunk();
	if (!result.valid())
	{
		sol::error error = result;
		p_error = error.what();
		return {};
	}
	if (result.return_count() != 1 || !result[0].is<sol::table>())
	{
		p_error = "'" + p_path + "' missing return expression";
		return {};
	}
	return result[0];
}
