/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScriptEngine.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <unordered_map>
#include <sol/sol.hpp>
#include <tracy/Tracy.hpp>

#include <OvDebug/Logger.h>
#include <OvDebug/Assertion.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/Scripting/ScriptEngine.h>
#include <OvCore/ECS/Components/Behaviour.h>
#include <OvCore/ECS/Actor.h>
#include <OvPhysics/Core/PhysicsEngine.h>
#include <OvTools/Utils/String.h>

void BindLuaActor(sol::state& p_state);
void BindLuaComponents(sol::state& p_state);
void BindLuaGlobal(sol::state& p_state);
void BindLuaMath(sol::state& p_state);
void BindLuaProfiler(sol::state& p_state);

namespace
{
	// A failing OnUpdate would otherwise spawn one error log per frame,
	// flooding the console (and costing performance). Each unique error is
	// logged once; the registry is cleared whenever the Lua context is
	// recreated (Reload), so fixed scripts that break again do log again.
	std::unordered_map<std::string, uint64_t> g_loggedLuaErrors;

	void LogLuaErrorOnce(const std::string& p_key, const std::string& p_message)
	{
		auto [it, inserted] = g_loggedLuaErrors.try_emplace(p_key, 0);
		if (inserted)
		{
			OVLOG_ERROR(p_message);
		}
		else
		{
			++it->second;
		}
	}

	void ClearLoggedLuaErrors()
	{
		g_loggedLuaErrors.clear();
	}

	template<typename... Args>
	void ExecuteLuaFunction(OvCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_functionName, Args&& ...p_args)
	{
		auto context = p_behaviour.GetScript();

		// Behaviours without a (valid) script can still receive lifecycle
		// calls (e.g. during teardown ordering); simply skip them instead of
		// asserting, which would crash release builds on a null dereference.
		if (!context.has_value() || !context->IsValid())
		{
			return;
		}

		const sol::table& table = *static_cast<OvCore::Scripting::LuaScript&>(context.value()).GetContext().table;

		// Only invoke actual functions: a data field sharing a lifecycle name
		// (e.g. OnUpdate = 5) must not produce an error every frame.
		sol::object functionObject = table[p_functionName];
		if (!functionObject.is<sol::function>())
		{
			return;
		}

		try
		{
			sol::protected_function pfr = functionObject.as<sol::protected_function>();
			auto pfrResult = pfr.call(table, std::forward<Args>(p_args)...);
			if (!pfrResult.valid())
			{
				sol::error err = pfrResult;
				LogLuaErrorOnce(p_behaviour.name + ":" + p_functionName + "|" + err.what(), err.what());
			}
		}
		catch (const sol::error& p_error)
		{
			LogLuaErrorOnce(p_behaviour.name + ":" + p_functionName + "|exception|" + p_error.what(), p_error.what());
		}
	}

	sol::table LoadScript(sol::state& p_luaState, const std::string& p_scriptName)
	{
		using namespace OvCore::Scripting;

		const auto result = p_luaState.safe_script_file(p_scriptName, &sol::script_pass_on_error);

		if (!result.valid())
		{
			sol::error err = result;
			OVLOG_ERROR(err.what());
			return {};
		}
		else
		{
			if (result.return_count() == 1 && result[0].is<sol::table>())
			{
				return result[0];
			}
			else
			{
				OVLOG_ERROR("'" + p_scriptName + "' missing return expression");
				return {};
			}
		}
	}

	bool RegisterBehaviour(sol::state& p_luaState, OvCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_scriptName)
	{
		auto table = LoadScript(p_luaState, p_scriptName);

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
		"    \"io\": \"disable\",\n"
		"    \"os\": \"disable\",\n"
		"    \"package\": \"disable\",\n"
		"    \"coroutine\": \"enable\"\n"
		"  }}\n"
			"}}\n",
			absolutePath.string(),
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
	return true;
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
		"function " + scriptTableName + ":OnAwake()\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnStart()\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnUpdate(deltaTime)\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnFixedUpdate(fixedDeltaTime)\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnLateUpdate(deltaTime)\n"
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

	if (!RegisterBehaviour(*m_context.luaState, p_toAdd, scriptPath.string()))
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
		p_toRemove.RemoveScript();
	}

	m_context.behaviours.erase(
		std::remove_if(m_context.behaviours.begin(), m_context.behaviours.end(),
			[&p_toRemove](std::reference_wrapper< OvCore::ECS::Components::Behaviour> behaviour) {
				return &p_toRemove == &behaviour.get();
			}
		)
	);

	// Unconsidering a script is impossible with Lua, we have to reparse every behaviours
	// @note this might be costly, we should look into it more seriously.
	Reload(); 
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
	if (m_context.luaState)
	{
		auto& context = m_context;

		if (context.behavioursSeenThisFrame.contains(&p_target))
		{
			// This behaviour was already updated this frame: a new frame
			// just started (OnUpdate runs once per behaviour per frame).
			context.behavioursSeenThisFrame.clear();
			++context.frameCount;
		}

		if (context.behavioursSeenThisFrame.empty())
		{
			// First behaviour of the frame: advance the global Time state
			// exactly once and publish it to the Time table.
			context.deltaTime = p_deltaTime;
			context.elapsedTime += p_deltaTime;

			auto& luaState = *context.luaState;
			luaState["Time"]["deltaTime"] = context.deltaTime;
			luaState["Time"]["elapsedTime"] = context.elapsedTime;
			luaState["Time"]["frameCount"] = context.frameCount;
			luaState["Time"]["fixedDeltaTime"] = OVSERVICE(OvPhysics::Core::PhysicsEngine).GetSettings().fixedTimeStep;
		}

		context.behavioursSeenThisFrame.insert(&p_target);
	}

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
	// Pure-computation libraries only: io/os/package stay disabled so scripts
	// cannot touch the file system or spawn processes, while string/table/
	// coroutine (essential for everyday scripting) are available.
	m_context.luaState->open_libraries(
		sol::lib::base,
		sol::lib::math,
		sol::lib::string,
		sol::lib::table,
		sol::lib::coroutine
	);

	BindLuaActor(*m_context.luaState);
	BindLuaComponents(*m_context.luaState);
	BindLuaGlobal(*m_context.luaState);
	BindLuaMath(*m_context.luaState);
	BindLuaProfiler(*m_context.luaState);

	// Default error handler for every protected call in this state: append a
	// Lua stack traceback to the error message so logged errors point at the
	// exact script function/line instead of a bare message. Level 1 keeps
	// the script frames while skipping the handler frame itself.
	m_context.luaState->set_function("__ov_error_handler", [](lua_State* L) -> int {
		const char* message = lua_tostring(L, -1);
		luaL_traceback(L, L, message ? message : "(unknown error)", 1);
		return 1;
	});
	sol::protected_function::set_default_handler((*m_context.luaState)["__ov_error_handler"].get<sol::function>());

	m_context.errorCount = 0;
	m_context.deltaTime = 0.0f;
	m_context.elapsedTime = 0.0f;
	m_context.frameCount = 0;
	m_context.behavioursSeenThisFrame.clear();
	ClearLoggedLuaErrors();

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<OvCore::ECS::Components::Behaviour> behaviour) {
			const auto scriptPath = m_context.projectAssetsPath / behaviour.get().name;
			if (!RegisterBehaviour(*m_context.luaState, behaviour.get(), scriptPath.string()))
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

	m_context.luaState.reset();
}
