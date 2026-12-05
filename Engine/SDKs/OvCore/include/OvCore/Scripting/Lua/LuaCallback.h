/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <optional>
#include <string>
#include <utility>

#include <lua.h>

#include <OvCore/Scripting/Lua/LuauBinding.h>

namespace OvCore::Scripting
{
	/**
	* Pushes a callback argument preserving engine object identity.
	*/
	template<typename T>
	void PushArgument(lua_State* p_state, T&& p_value)
	{
		using U = std::remove_cv_t<std::remove_reference_t<T>>;

		if constexpr (std::is_reference_v<T> && Luau::IsBindableClass<U>::value)
			Luau::PushRef<U>(p_state, std::addressof(p_value));
		else
			Luau::PushValue(p_state, std::forward<T>(p_value));
	}

	/**
	* Resolves the callback for every invocation: Luau scripts may replace
	* methods dynamically or provide them through a metatable.
	*/
	template<typename... Args>
	std::optional<std::string> InvokeLuaCallback(
		lua_State* p_state,
		int p_tableRef,
		const char* p_name,
		Args&&... p_args
	)
	{
		const int initialTop = lua_gettop(p_state);
		struct StackRestore
		{
			lua_State* state;
			int top;
			~StackRestore() { lua_settop(state, top); }
		} restore{ p_state, initialTop };

		lua_getref(p_state, p_tableRef);
		if (!lua_istable(p_state, -1))
			return std::string("Invalid script table");

		lua_getfield(p_state, -1, p_name);
		if (lua_isnil(p_state, -1))
			return std::nullopt;

		lua_pushvalue(p_state, -2); // self
		int argumentCount = 1;
		(PushArgument(p_state, std::forward<Args>(p_args)), ...);
		argumentCount += static_cast<int>(sizeof...(Args));

		if (lua_pcall(p_state, argumentCount, 0, 0) != LUA_OK)
		{
			const char* error = lua_tostring(p_state, -1);
			return error ? std::string(error) : std::string("Unknown Luau error");
		}

		return std::nullopt;
	}
}
