/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptEngine.h>
#include <OvCore/Scripting/Lua/LuaScriptCache.h>
#include <OvCore/Scripting/Lua/LuaCallback.h>
#include <OvCore/Scripting/Lua/LuaProjectConfig.h>
#include <OvCore/Scripting/Lua/LuaScript.h>
#include <OvCore/Scripting/Lua/LuauBinding.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <luacode.h>
#include <tracy/Tracy.hpp>

#include <OvDebug/Logger.h>
#include <OvDebug/Assertion.h>
#include <OvCore/Scripting/ScriptEngine.h>
#include <OvCore/ECS/Components/Behaviour.h>
#include <OvCore/ECS/Actor.h>
#include <OvTools/Utils/String.h>

void BindLuaActor(lua_State* p_state);
void BindLuaComponents(lua_State* p_state);
void BindLuaGlobal(lua_State* p_state);
void BindLuaMath(lua_State* p_state);
void BindLuaProfiler(lua_State* p_state);

namespace
{
	template<typename... Args>
	void ExecuteLuaFunction(OvCore::ECS::Components::Behaviour& p_behaviour, const char* p_functionName, Args&& ...p_args)
	{
		auto context = p_behaviour.GetScript();

		// Failed scripts are already reported at load time. In particular, the
		// standalone game may encounter them without the editor's IsOk check.
		if (!context || !context->IsValid()) return;

		auto& script = static_cast<OvCore::Scripting::LuaScript&>(context.value());
		const auto& scriptContext = script.GetContext();

		if (auto error = OvCore::Scripting::InvokeLuaCallback(
			scriptContext.state, scriptContext.tableRef, p_functionName, std::forward<Args>(p_args)...))
		{
			OVLOG_ERROR(*error);
		}
	}

	bool RegisterBehaviour(OvCore::Scripting::LuaScriptEngineContext& p_context, OvCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_scriptName)
	{
		std::string error;
		const int tableRef = p_context.scriptCache->Load(p_context.luaState, p_scriptName, error);
		if (!error.empty()) OVLOG_ERROR(error);

		p_behaviour.SetScript(std::make_unique<OvCore::Scripting::LuaScript>(p_context.luaState, tableRef));

		// Update the script context to add the owner reference
		if (auto context = p_behaviour.GetScript(); context.has_value() && context->IsValid())
		{
			auto& luaScript = static_cast<OvCore::Scripting::LuaScript&>(context.value());
			luaScript.SetOwner(p_behaviour.owner);
			return true;
		}

		return false;
	}

	std::string GetLuarcFileContent(
		const std::filesystem::path& p_engineResourcesFolder
	)
	{
		const auto absolutePath = std::filesystem::absolute(p_engineResourcesFolder);

		return std::format(
			"{{\n"
			"  \"workspace.library\": [\"{}\"],\n"
			"  \"runtime.version\": \"Luau\",\n"
			"  \"runtime.builtin\": {{\n"
			"    \"basic\": \"enable\",\n"
			"    \"math\": \"enable\",\n"
			"    \"string\": \"enable\",\n"
			"    \"table\": \"enable\",\n"
			"    \"os\": \"enable\",\n"
			"    \"coroutine\": \"enable\",\n"
			"    \"debug\": \"enable\",\n"
			"    \"utf8\": \"enable\",\n"
			"    \"bit32\": \"enable\",\n"
			"    \"buffer\": \"enable\"\n"
			"  }}\n"
			"}}\n",
			OvCore::Scripting::EscapeJsonString(absolutePath.generic_string())
		);
	}

	void SetRegistryString(lua_State* p_state, const char* p_key, const std::string& p_value)
	{
		lua_pushlstring(p_state, p_value.data(), p_value.size());
		lua_setfield(p_state, LUA_REGISTRYINDEX, p_key);
	}

	bool CompileFile(lua_State* p_state, const std::filesystem::path& p_path, std::string& p_error)
	{
		std::ifstream input(p_path, std::ios::binary);
		if (!input)
		{
			p_error = "Cannot read module '" + p_path.string() + "'";
			return false;
		}

		std::string contents{ std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };
		if (input.bad())
		{
			p_error = "Cannot read module '" + p_path.string() + "'";
			return false;
		}

		lua_CompileOptions options{};
		options.optimizationLevel = 1;
		options.debugLevel = 1;

		size_t bytecodeSize = 0;
		char* bytecode = luau_compile(contents.data(), contents.size(), &options, &bytecodeSize);
		if (!bytecode)
		{
			p_error = "Failed to compile module '" + p_path.string() + "'";
			return false;
		}

		const int status = luau_load(p_state, p_path.string().c_str(), bytecode, bytecodeSize, 0);
		free(bytecode);

		if (status != LUA_OK)
		{
			const char* error = lua_tostring(p_state, -1);
			p_error = error ? error : "Failed to load module";
			lua_pop(p_state, 1);
			return false;
		}

		return true;
	}

	int LuaRequire(lua_State* p_state)
	{
		const char* name = luaL_checkstring(p_state, 1);

		lua_getfield(p_state, LUA_REGISTRYINDEX, "__overload_loaded");
		const int loadedIndex = lua_absindex(p_state, -1);

		lua_getfield(p_state, loadedIndex, name);
		if (!lua_isnil(p_state, -1))
		{
			lua_remove(p_state, loadedIndex);
			return 1;
		}
		lua_pop(p_state, 1);

		lua_getfield(p_state, LUA_REGISTRYINDEX, "__overload_assets");
		const std::filesystem::path root = lua_tostring(p_state, -1) ? std::filesystem::path(lua_tostring(p_state, -1)) : std::filesystem::path{};
		lua_pop(p_state, 1);

		std::string moduleName(name);
		std::replace(moduleName.begin(), moduleName.end(), '.', '/');

		const std::vector<std::filesystem::path> candidates{
			root / (moduleName + ".lua"),
			root / (moduleName + ".luau"),
			root / moduleName,
			root / moduleName / "init.lua",
			root / moduleName / "init.luau"
		};

		std::filesystem::path modulePath;
		for (const auto& candidate : candidates)
		{
			if (std::filesystem::is_regular_file(candidate))
			{
				modulePath = candidate;
				break;
			}
		}

		if (modulePath.empty())
		{
			lua_pop(p_state, 1); // loaded table
			luaL_error(p_state, "module '%s' not found", name); return 0;
		}

		std::string error;
		if (!CompileFile(p_state, modulePath, error))
		{
			lua_pop(p_state, 1); // loaded table
			luaL_error(p_state, "%s", error.c_str());
			return 0;
		}

		if (lua_pcall(p_state, 0, 1, 0) != LUA_OK)
		{
			lua_error(p_state);
			return 0;
		}

		lua_pushvalue(p_state, -1);
		lua_setfield(p_state, loadedIndex, name);
		lua_remove(p_state, loadedIndex);
		return 1;
	}

	void InstallRequire(lua_State* p_state, const std::filesystem::path& p_projectAssetsPath)
	{
		SetRegistryString(p_state, "__overload_assets", std::filesystem::absolute(p_projectAssetsPath).string());

		lua_newtable(p_state);
		lua_setfield(p_state, LUA_REGISTRYINDEX, "__overload_loaded");

		lua_pushcfunction(p_state, &LuaRequire, "require");
		lua_setglobal(p_state, "require");
	}
}

template<>
OvCore::Scripting::LuaScriptEngineBase::TScriptEngine(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
)
{
	m_context.projectAssetsPath = p_projectAssetsPath;
	m_context.engineAssetsPath = p_engineAssetsPath;
}

template<>
OvCore::Scripting::LuaScriptEngineBase::~TScriptEngine() {}

template<>
bool OvCore::Scripting::LuaScriptEngineBase::CreateProjectFiles(const std::filesystem::path& p_projectFolder, bool p_force)
{
	// Create a .luarc.json file at the root of the user's project.
	// This file will allow Luau LSPs to properly discover symbols exposed by Overload.
	const std::filesystem::path luarcPath = p_projectFolder / ".luarc.json";

	// Prevent the .luarc.json from being overrided UNLESS p_force is used
	if (!p_force && std::filesystem::exists(luarcPath))
	{
		return true;
	}

	std::ofstream luarc(luarcPath);
	luarc << GetLuarcFileContent(m_context.engineAssetsPath);
	luarc.flush();
	return static_cast<bool>(luarc);
}

template<>
std::string OvCore::Scripting::LuaScriptEngineBase::GetDefaultExtension()
{
	return ".lua";
}

template<>
std::unordered_set<std::string> OvCore::Scripting::LuaScriptEngineBase::GetValidExtensions()
{
	return { ".lua", ".luau" };
}

template<>
std::string OvCore::Scripting::LuaScriptEngineBase::GetDefaultScriptContent(const std::string& p_name)
{
	std::string scriptTableName = p_name;
	OvTools::Utils::String::ReplaceAll(scriptTableName, " ", "_");

	return
		"---@class " + scriptTableName + " : Behaviour\n"
		"local " + scriptTableName + " =\n"
		"{\n"
		"}\n"
		"\n"
		"function " + scriptTableName + ":OnStart()\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnUpdate(deltaTime)\n"
		"end\n"
		"\n"
		"return " + scriptTableName;
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::AddBehaviour(OvCore::ECS::Components::Behaviour& p_toAdd)
{
	OVASSERT(m_context.luaState != nullptr, "No valid Luau context");

	m_context.behaviours.push_back(std::ref(p_toAdd));

	const auto scriptPath = m_context.projectAssetsPath / p_toAdd.name;

	if (!RegisterBehaviour(m_context, p_toAdd, scriptPath.string()))
	{
		++m_context.errorCount;
	}
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::Reload()
{
	static_cast<LuaScriptEngine&>(*this).DestroyContext();
	static_cast<LuaScriptEngine&>(*this).CreateContext();
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::RemoveBehaviour(OvCore::ECS::Components::Behaviour& p_toRemove)
{
	if (m_context.luaState)
	{
		if (auto script = p_toRemove.GetScript(); script && !script->IsValid() && m_context.errorCount > 0)
			--m_context.errorCount;
		p_toRemove.RemoveScript();
	}

	m_context.behaviours.erase(
		std::remove_if(m_context.behaviours.begin(), m_context.behaviours.end(),
			[&p_toRemove](std::reference_wrapper< OvCore::ECS::Components::Behaviour> behaviour) {
				return &p_toRemove == &behaviour.get();
			}
		), m_context.behaviours.end()
	);

	// The table belongs to this behaviour. Removing it does not require tearing
	// down the Luau VM or resetting unrelated behaviours.
}

template<>
bool OvCore::Scripting::LuaScriptEngineBase::IsOk() const
{
	return m_context.luaState && m_context.errorCount == 0;
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnAwake(OvCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnAwake");
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnStart(OvCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnStart");
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnEnable(OvCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnEnable");
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnDisable(OvCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnDisable");
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnDestroy(OvCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnDestroy");
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnUpdate(OvCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnUpdate", p_deltaTime);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnFixedUpdate(OvCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnFixedUpdate", p_deltaTime);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnLateUpdate(OvCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnLateUpdate", p_deltaTime);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnCollisionEnter(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionEnter", p_otherObject);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnCollisionStay(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionStay", p_otherObject);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnCollisionExit(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionExit", p_otherObject);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnTriggerEnter(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerEnter", p_otherObject);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnTriggerStay(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerStay", p_otherObject);
}

template<>
void OvCore::Scripting::LuaScriptEngineBase::OnTriggerExit(OvCore::ECS::Components::Behaviour& p_target, OvCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerExit", p_otherObject);
}

OvCore::Scripting::LuaScriptEngine::LuaScriptEngine(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
) : OvCore::Scripting::LuaScriptEngineBase(
	p_projectAssetsPath,
	p_engineAssetsPath
)
{
	CreateContext();
}

OvCore::Scripting::LuaScriptEngine::~LuaScriptEngine()
{
	DestroyContext();
}

void OvCore::Scripting::LuaScriptEngine::CreateContext()
{
	OVASSERT(m_context.luaState == nullptr, "A Luau context already exists!");

	m_context.luaState = luaL_newstate();
	OVASSERT(m_context.luaState != nullptr, "Failed to create the Luau state");

	m_context.scriptCache = std::make_shared<LuaScriptCache>();

	// Project scripts are trusted code, not a sandbox. Open Luau's standard
	// libraries (base, coroutine, table, os, string, math, utf8, debug, ...).
	luaL_openlibs(m_context.luaState);
	InstallRequire(m_context.luaState, m_context.projectAssetsPath);

	BindLuaActor(m_context.luaState);
	BindLuaComponents(m_context.luaState);
	BindLuaGlobal(m_context.luaState);
	BindLuaMath(m_context.luaState);
	BindLuaProfiler(m_context.luaState);

	m_context.errorCount = 0;

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<OvCore::ECS::Components::Behaviour> behaviour) {
			const auto scriptPath = m_context.projectAssetsPath / behaviour.get().name;
			if (!RegisterBehaviour(m_context, behaviour.get(), scriptPath.string()))
			{
				++m_context.errorCount;
			}
		}
	);

	if (m_context.errorCount > 0)
	{
		const std::string message = std::to_string(m_context.errorCount) + " script(s) failed to register";
		OVLOG_ERROR(message);
	}
}

void OvCore::Scripting::LuaScriptEngine::DestroyContext()
{
	OVASSERT(m_context.luaState != nullptr, "No valid Luau context");

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<OvCore::ECS::Components::Behaviour> behaviour)
		{
			behaviour.get().RemoveScript();
		}
	);

	// Cached bytecode references the state and must be released before it closes.
	m_context.scriptCache.reset();
	lua_close(m_context.luaState);
	m_context.luaState = nullptr;
}
