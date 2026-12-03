/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptEngine.h>
#include <OvCore/Scripting/Lua/LuaScriptCache.h>
#include <OvCore/Scripting/Lua/LuaCallback.h>
#include <OvCore/Scripting/Lua/LuaProjectConfig.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <sol/sol.hpp>
#include <tracy/Tracy.hpp>

#include <OvDebug/Logger.h>
#include <OvDebug/Assertion.h>
#include <OvCore/Scripting/ScriptEngine.h>
#include <OvCore/ECS/Components/Behaviour.h>
#include <OvCore/ECS/Actor.h>
#include <OvTools/Utils/String.h>

void BindLuaActor(sol::state& p_state);
void BindLuaComponents(sol::state& p_state);
void BindLuaGlobal(sol::state& p_state);
void BindLuaMath(sol::state& p_state);
void BindLuaProfiler(sol::state& p_state);

namespace
{
	template<typename... Args>
	void ExecuteLuaFunction(OvCore::ECS::Components::Behaviour& p_behaviour, const char* p_functionName, Args&& ...p_args)
	{
		auto context = p_behaviour.GetScript();

		// Failed scripts are already reported at load time. In particular, the
		// standalone game may encounter them without the editor's IsOk check.
		if (!context || !context->IsValid()) return;

		const sol::table& table = *static_cast<OvCore::Scripting::LuaScript&>(context.value()).GetContext().table;

		try
		{
			if (auto error = OvCore::Scripting::InvokeLuaCallback(table, p_functionName, std::forward<Args>(p_args)...))
				OVLOG_ERROR(*error);
		}
		catch (const sol::error& p_error)
		{
			OVLOG_ERROR(p_error.what());
		}
	}

	bool RegisterBehaviour(OvCore::Scripting::LuaScriptEngineContext& p_context, OvCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_scriptName)
	{
		std::string error;
		auto table = p_context.scriptCache->Load(*p_context.luaState, p_scriptName, error);
		if (!error.empty()) OVLOG_ERROR(error);

		p_behaviour.SetScript(std::make_unique<OvCore::Scripting::LuaScript>(table));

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
			"  \"runtime.version\": \"Lua {}.{}\",\n"
			"  \"runtime.builtin\": {{\n"
			"    \"basic\": \"enable\",\n"
			"    \"math\": \"enable\",\n"
			"    \"string\": \"enable\",\n"
			"    \"table\": \"enable\",\n"
			"    \"io\": \"enable\",\n"
			"    \"os\": \"enable\",\n"
			"    \"package\": \"enable\",\n"
			"    \"coroutine\": \"enable\",\n"
			"    \"debug\": \"enable\",\n"
			"    \"utf8\": \"enable\"\n"
			"  }}\n"
			"}}\n",
			OvCore::Scripting::EscapeJsonString(absolutePath.generic_string()),
			LUA_VERSION_MAJOR,
			LUA_VERSION_MINOR
		);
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
	// This file will allow Lua LSPs to properly discover Lua symbols exposed by Overload.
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
	return { GetDefaultExtension() };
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
	OVASSERT(m_context.luaState != nullptr, "No valid Lua context");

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
	// down the Lua VM or resetting unrelated behaviours.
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
	OVASSERT(m_context.luaState == nullptr, "A Lua context already exists!");

	m_context.luaState = std::make_unique<sol::state>();
	m_context.scriptCache = std::make_shared<LuaScriptCache>();
	// Project scripts are trusted code, not a sandbox. Provide the standard Lua
	// libraries so modules, coroutines, strings, and file I/O work normally.
	m_context.luaState->open_libraries(sol::lib::base, sol::lib::package, sol::lib::coroutine,
		sol::lib::string, sol::lib::os, sol::lib::math, sol::lib::table,
		sol::lib::debug, sol::lib::io, sol::lib::utf8);
	const auto assets = std::filesystem::absolute(m_context.projectAssetsPath);
	sol::table package = (*m_context.luaState)["package"];
	const std::string defaultPath = package["path"];
	package["path"] = (assets / "?.lua").generic_string() + ";" +
		(assets / "?" / "init.lua").generic_string() + ";" + defaultPath;

	BindLuaActor(*m_context.luaState);
	BindLuaComponents(*m_context.luaState);
	BindLuaGlobal(*m_context.luaState);
	BindLuaMath(*m_context.luaState);
	BindLuaProfiler(*m_context.luaState);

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
	OVASSERT(m_context.luaState != nullptr, "No valid Lua context");

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<OvCore::ECS::Components::Behaviour> behaviour)
		{
			behaviour.get().RemoveScript();
		}
	);

	// Cached functions reference the state and must be released before it closes.
	m_context.scriptCache.reset();
	m_context.luaState.reset();
}
