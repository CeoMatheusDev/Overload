/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <lua.h>

#include <OvCore/Scripting/Common/TScript.h>

namespace OvCore::ECS
{
	class Actor;
}

namespace OvCore::Scripting
{
	/**
	* Luau script context. The script table is pinned in the Lua registry so it
	* stays alive for as long as the behaviour exists.
	*/
	struct LuaScriptContext
	{
		lua_State* state = nullptr;
		int tableRef = LUA_NOREF;
	};

	using LuaScriptBase = TScript<EScriptingLanguage::LUA, LuaScriptContext>;

	/**
	* Luau script implementation
	*/
	class LuaScript : public LuaScriptBase
	{
	public:
		/**
		* Constructor of the Luau script
		* @param p_state
		* @param p_tableRef Registry reference to the script table
		*/
		LuaScript(lua_State* p_state, int p_tableRef);

		/**
		* Sets the owner of the script
		* @param p_owner
		*/
		void SetOwner(OvCore::ECS::Actor& p_owner);
	};
}
