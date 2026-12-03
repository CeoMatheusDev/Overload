/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <optional>
#include <string>
#include <utility>

#include <sol/sol.hpp>

namespace OvCore::Scripting
{
	// Resolve the callback for every invocation: Lua scripts may replace methods
	// dynamically or provide them through a metatable. Use stack references so
	// the common missing-callback path never allocates a Lua registry reference.
	template<typename... Args>
	std::optional<std::string> InvokeLuaCallback(const sol::table& p_table, const char* p_name, Args&&... p_args)
	{
		auto* state = p_table.lua_state();
		const int initialTop = lua_gettop(state);
		struct StackRestore
		{
			lua_State* state;
			int top;
			~StackRestore() { lua_settop(state, top); }
		} restore{state, initialTop};

		p_table.push();
		lua_getfield(state, -1, p_name);
		if (lua_isnil(state, -1)) return std::nullopt;

		sol::stack_protected_function callback(state, -1);
		auto result = callback.call(p_table, std::forward<Args>(p_args)...);
		if (!result.valid())
		{
			sol::error error = result;
			return std::string(error.what());
		}
		return std::nullopt;
	}
}
