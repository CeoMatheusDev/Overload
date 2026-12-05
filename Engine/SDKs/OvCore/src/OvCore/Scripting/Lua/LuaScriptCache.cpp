/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptCache.h>

#include <cstdlib>
#include <fstream>
#include <iterator>

#include <luacode.h>

namespace
{
	std::string PopError(lua_State* p_state)
	{
		const char* error = lua_tostring(p_state, -1);
		std::string message = error ? error : "Unknown Luau error";
		lua_pop(p_state, 1);
		return message;
	}
}

int OvCore::Scripting::LuaScriptCache::Load(lua_State* p_state, const std::string& p_path, std::string& p_error)
{
	p_error.clear();

	std::ifstream input(p_path, std::ios::binary);
	if (!input)
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "'";
		return LUA_NOREF;
	}

	std::string contents{ std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
	if (input.bad())
	{
		m_entries.erase(p_path);
		p_error = "Cannot read script '" + p_path + "'";
		return LUA_NOREF;
	}

	auto found = m_entries.find(p_path);
	if (found == m_entries.end() || found->second.contents != contents)
	{
		lua_CompileOptions options{};
		options.optimizationLevel = 1;
		options.debugLevel = 1;

		size_t bytecodeSize = 0;
		char* bytecode = luau_compile(contents.data(), contents.size(), &options, &bytecodeSize);
		if (!bytecode)
		{
			m_entries.erase(p_path);
			p_error = "Failed to compile script '" + p_path + "'";
			return LUA_NOREF;
		}

		Entry entry;
		entry.contents = std::move(contents);
		entry.bytecode.assign(bytecode, bytecodeSize);
		free(bytecode);

		found = m_entries.insert_or_assign(p_path, std::move(entry)).first;
	}

	if (luau_load(p_state, p_path.c_str(), found->second.bytecode.data(), found->second.bytecode.size(), 0) != LUA_OK)
	{
		p_error = PopError(p_state);
		return LUA_NOREF;
	}

	if (lua_pcall(p_state, 0, 1, 0) != LUA_OK)
	{
		p_error = PopError(p_state);
		return LUA_NOREF;
	}

	if (!lua_istable(p_state, -1))
	{
		lua_pop(p_state, 1);
		p_error = "'" + p_path + "' missing return expression";
		return LUA_NOREF;
	}

	const int reference = lua_ref(p_state, -1);
	lua_pop(p_state, 1);
	return reference;
}
