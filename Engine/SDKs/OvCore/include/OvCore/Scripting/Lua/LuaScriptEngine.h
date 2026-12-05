/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include <lua.h>

#include <OvCore/Scripting/Common/TScriptEngine.h>

namespace OvCore::ECS::Components
{
	class Behaviour;
}

namespace OvCore::Scripting
{
	/**
	* Luau script engine context
	*/
	class LuaScriptCache;

	struct LuaScriptEngineContext
	{
		lua_State* luaState = nullptr;
		std::shared_ptr<LuaScriptCache> scriptCache;
		std::filesystem::path projectAssetsPath;
		std::filesystem::path engineAssetsPath;
		std::vector<std::reference_wrapper<OvCore::ECS::Components::Behaviour>> behaviours;
		uint32_t errorCount = 0;
	};

	using LuaScriptEngineBase = TScriptEngine<EScriptingLanguage::LUA, LuaScriptEngineContext>;

	/**
	* Luau script engine implementation
	*/
	class LuaScriptEngine : public LuaScriptEngineBase
	{
	public:
		/**
		* Constructor of the Luau script engine
		* @param p_projectAssetsPath
		* @param p_engineAssetsPath
		*/
		LuaScriptEngine(
			const std::filesystem::path& p_projectAssetsPath,
			const std::filesystem::path& p_engineAssetsPath
		);

		/**
		* Destructor of the Luau script engine
		*/
		virtual ~LuaScriptEngine();

		/**
		* Creates the Luau state
		*/
		void CreateContext();

		/**
		* Destroys the Luau state
		*/
		void DestroyContext();
	};
}
