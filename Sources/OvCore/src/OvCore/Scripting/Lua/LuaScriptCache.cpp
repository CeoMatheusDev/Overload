/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptCache.h>

sol::table OvCore::Scripting::LuaScriptCache::Load(sol::state& p_state, const std::string& p_path, std::string& p_error)
{
	p_error.clear();
	std::error_code ec;
	const auto modified = std::filesystem::last_write_time(p_path, ec);
	if (ec)
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "': " + ec.message();
		return {};
	}
	const auto size = std::filesystem::file_size(p_path, ec);
	if (ec)
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "': " + ec.message();
		return {};
	}

	auto found = m_entries.find(p_path);
	if (found == m_entries.end() || found->second.modified != modified || found->second.size != size)
	{
		m_entries.erase(p_path);
		auto loaded = p_state.load_file(p_path);
		if (!loaded.valid())
		{
			sol::error error = loaded;
			p_error = error.what();
			return {};
		}
		sol::protected_function chunk = loaded;
		found = m_entries.emplace(p_path, Entry{modified, size, std::move(chunk)}).first;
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
