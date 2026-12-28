/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>
#include <optional>
#include <string>

#include <OvDebug/Logger.h>
#include <OvAudio/Resources/Sound.h>
#include <OvCore/Resources/Material.h>
#include <OvRendering/Resources/Model.h>
#include <OvRendering/Resources/Shader.h>
#include <OvRendering/Resources/Texture.h>
#include <OvMaths/FVector2.h>
#include <OvMaths/FVector3.h>
#include <OvTools/Utils/PathParser.h>
#include <OvTools/Utils/Random.h>

#include "OvCore/ECS/Actor.h"
#include "OvCore/ECS/PhysicsWrapper.h"
#include "OvCore/Global/ServiceLocator.h"
#include "OvCore/Helpers/InputHelpers.h"
#include "OvCore/SceneSystem/SceneManager.h"
#include "OvCore/ResourceManagement/ModelManager.h"
#include "OvCore/ResourceManagement/ShaderManager.h"
#include "OvCore/ResourceManagement/TextureManager.h"
#include "OvCore/ResourceManagement/MaterialManager.h"
#include "OvCore/ResourceManagement/SoundManager.h"
#include "OvCore/Scripting/Common/ScriptPropertyValue.h"

#include <OvPhysics/Entities/PhysicalObject.h>

#include <OvWindowing/Cursor/ECursorShape.h>
#include <OvWindowing/Inputs/InputManager.h>

#include <sol/sol.hpp>

void BindLuaGlobal(sol::state& p_luaState)
{
	using namespace OvWindowing;
	using namespace OvWindowing::Inputs;
	using namespace OvMaths;
	using namespace OvCore::Scripting;
	using namespace OvCore::ECS;
	using namespace OvCore::SceneSystem;
	using namespace OvCore::ResourceManagement;

	// Asset reference type, used in script local tables to declare asset properties.
	// The inspector renders an asset picker for any field initialised with one of the
	// factory functions below (Model(), Texture(), Shader(), Material(), Sound(), Prefab()).
	p_luaState.new_usertype<AssetRef>("AssetRef",
		"path", &AssetRef::path
	);

	// Resource types: registered so resource pointers returned by the
	// managers (Resources.GetModel(...), ...) and consumed by setters
	// (ModelRenderer:SetModel(...), AudioSource:SetSound(...), ...) round-trip
	// through Lua with a proper metatable. These type names are registered
	// BEFORE the AssetRef factory globals below (Model(), Texture(), ...)
	// overwrite them, exactly like the Actor/ActorRef pattern further down:
	// the registry keeps the metatable, the global becomes the factory.
	p_luaState.new_usertype<OvRendering::Resources::Model>("Model",
		"path", &OvRendering::Resources::Model::path
	);

	p_luaState.new_usertype<OvRendering::Resources::Texture>("Texture",
		"path", &OvRendering::Resources::Texture::path
	);

	p_luaState.new_usertype<OvRendering::Resources::Shader>("Shader",
		"path", &OvRendering::Resources::Shader::path
	);

	p_luaState.new_usertype<OvCore::Resources::Material>("Material",
		"path", &OvCore::Resources::Material::path
	);

	p_luaState.new_usertype<OvAudio::Resources::Sound>("Sound",
		"path", &OvAudio::Resources::Sound::path
	);

	using EFT = OvTools::Utils::PathParser::EFileType;
	p_luaState["Model"]    = []() { return AssetRef{EFT::MODEL,    ""}; };
	p_luaState["Texture"]  = []() { return AssetRef{EFT::TEXTURE,  ""}; };
	p_luaState["Shader"]   = []() { return AssetRef{EFT::SHADER,   ""}; };
	p_luaState["Material"] = []() { return AssetRef{EFT::MATERIAL, ""}; };
	p_luaState["Sound"]    = []() { return AssetRef{EFT::SOUND,    ""}; };
	p_luaState["Prefab"]   = []() { return AssetRef{EFT::PREFAB,   ""}; };

	// ActorRef is a C++-only internal sentinel type. It is registered so that sol2 can
	// identify it via is<ActorRef>() in GetDefaultProperties. The Lua-visible factory is
	// named "Actor" (overrides the non-callable Actor usertype with a factory lambda) so
	// scripts can write: actor = Actor()
	// After the inspector resolves the field, self.actor becomes the real Actor*.
	p_luaState.new_usertype<ActorRef>("_ActorRef",
		"guid", &ActorRef::guid
	);

	// Override "Actor" global with a factory that returns a sentinel ActorRef{0}.
	// The Actor metatable (registered by LuaActorBindings) remains intact on Actor* values.
	p_luaState["Actor"] = []() { return ActorRef{0}; };

	p_luaState.new_usertype<Scene>("Scene",
		"FindActorByName", &Scene::FindActorByName,
		"FindActorByTag", &Scene::FindActorByTag,
		"FindActorsByName", &Scene::FindActorsByName,
		"FindActorsByTag", &Scene::FindActorsByTag,
		// Accepts the same 16-digit hex string Actor:GetGUID() returns (a raw
		// integer would overflow Lua's signed 64-bit integers for large GUIDs)
		"FindActorByGUID", [](Scene& p_scene, const sol::object& p_guid) -> Actor* {
			if (p_guid.is<std::string>())
			{
				try
				{
					return p_scene.FindActorByGUID(std::stoull(p_guid.as<std::string>(), nullptr, 16));
				}
				catch (...)
				{
					return nullptr;
				}
			}
			if (p_guid.is<uint64_t>())
			{
				return p_scene.FindActorByGUID(p_guid.as<uint64_t>());
			}
			if (p_guid.is<int64_t>())
			{
				return p_scene.FindActorByGUID(static_cast<uint64_t>(p_guid.as<int64_t>()));
			}
			return nullptr;
		},
		"FindActorByID", &Scene::FindActorByID,
		"DestroyActor", &Scene::DestroyActor,
		"CreateActor", sol::overload(
			sol::resolve<Actor&(void)>(&Scene::CreateActor),
			sol::resolve<Actor&(const std::string&, const std::string&)>(&Scene::CreateActor)),
		"InstantiatePrefab", sol::overload(
			[](Scene& p_scene, const AssetRef& p_prefab) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path);
			},
			[](Scene& p_scene, const AssetRef& p_prefab, Actor& p_parent) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path, p_parent);
			})
	);

	p_luaState.new_enum<EKey>("Key", {
		{"UNKNOWN",			EKey::KEY_UNKNOWN},
		{"SPACE",			EKey::KEY_SPACE},
		{"APOSTROPHE",		EKey::KEY_APOSTROPHE},
		{"COMMA",			EKey::KEY_COMMA},
		{"MINUS",			EKey::KEY_MINUS},
		{"PERIOD",			EKey::KEY_PERIOD},
		{"SLASH",			EKey::KEY_SLASH},
		{"ALPHA_0",			EKey::KEY_0},
		{"ALPHA_1",			EKey::KEY_1},
		{"ALPHA_2",			EKey::KEY_2},
		{"ALPHA_3",			EKey::KEY_3},
		{"ALPHA_4",			EKey::KEY_4},
		{"ALPHA_5",			EKey::KEY_5},
		{"ALPHA_6",			EKey::KEY_6},
		{"ALPHA_7",			EKey::KEY_7},
		{"ALPHA_8",			EKey::KEY_8},
		{"ALPHA_9",			EKey::KEY_9},
		{"SEMICOLON",		EKey::KEY_SEMICOLON},
		{"EQUAL",			EKey::KEY_EQUAL},
		{"A",				EKey::KEY_A},
		{"B",				EKey::KEY_B},
		{"C",				EKey::KEY_C},
		{"D",				EKey::KEY_D},
		{"E",				EKey::KEY_E},
		{"F",				EKey::KEY_F},
		{"G",				EKey::KEY_G},
		{"H",				EKey::KEY_H},
		{"I",				EKey::KEY_I},
		{"J",				EKey::KEY_J},
		{"K",				EKey::KEY_K},
		{"L",				EKey::KEY_L},
		{"M",				EKey::KEY_M},
		{"N",				EKey::KEY_N},
		{"O",				EKey::KEY_O},
		{"P",				EKey::KEY_P},
		{"Q",				EKey::KEY_Q},
		{"R",				EKey::KEY_R},
		{"S",				EKey::KEY_S},
		{"T",				EKey::KEY_T},
		{"U",				EKey::KEY_U},
		{"V",				EKey::KEY_V},
		{"W",				EKey::KEY_W},
		{"X",				EKey::KEY_X},
		{"Y",				EKey::KEY_Y},
		{"Z",				EKey::KEY_Z},
		{"LEFT_BRACKET",	EKey::KEY_LEFT_BRACKET},
		{"BACKSLASH",		EKey::KEY_BACKSLASH},
		{"RIGHT_BRACKET",	EKey::KEY_RIGHT_BRACKET},
		{"GRAVE_ACCENT",	EKey::KEY_GRAVE_ACCENT},
		{"WORLD_1",			EKey::KEY_WORLD_1},
		{"WORLD_2",			EKey::KEY_WORLD_2},
		{"ESCAPE",			EKey::KEY_ESCAPE},
		{"ENTER",			EKey::KEY_ENTER},
		{"TAB",				EKey::KEY_TAB},
		{"BACKSPACE",		EKey::KEY_BACKSPACE},
		{"INSERT",			EKey::KEY_INSERT},
		{"DELETE",			EKey::KEY_DELETE},
		{"RIGHT",			EKey::KEY_RIGHT},
		{"LEFT",			EKey::KEY_LEFT},
		{"DOWN",			EKey::KEY_DOWN},
		{"UP",				EKey::KEY_UP},
		{"PAGE_UP",			EKey::KEY_PAGE_UP},
		{"PAGE_DOWN",		EKey::KEY_PAGE_DOWN},
		{"HOME",			EKey::KEY_HOME},
		{"END",				EKey::KEY_END},
		{"CAPS_LOCK",		EKey::KEY_CAPS_LOCK},
		{"SCROLL_LOCK",		EKey::KEY_SCROLL_LOCK},
		{"NUM_LOCK",		EKey::KEY_NUM_LOCK},
		{"PRINT_SCREEN",	EKey::KEY_PRINT_SCREEN},
		{"PAUSE",			EKey::KEY_PAUSE},
		{"F1",				EKey::KEY_F1},
		{"F2",				EKey::KEY_F2},
		{"F3",				EKey::KEY_F3},
		{"F4",				EKey::KEY_F4},
		{"F5",				EKey::KEY_F5},
		{"F6",				EKey::KEY_F6},
		{"F7",				EKey::KEY_F7},
		{"F8",				EKey::KEY_F8},
		{"F9",				EKey::KEY_F9},
		{"F10",				EKey::KEY_F10},
		{"F11",				EKey::KEY_F11},
		{"F12",				EKey::KEY_F12},
		{"F13",				EKey::KEY_F13},
		{"F14",				EKey::KEY_F14},
		{"F15",				EKey::KEY_F15},
		{"F16",				EKey::KEY_F16},
		{"F17",				EKey::KEY_F17},
		{"F18",				EKey::KEY_F18},
		{"F19",				EKey::KEY_F19},
		{"F20",				EKey::KEY_F20},
		{"F21",				EKey::KEY_F21},
		{"F22",				EKey::KEY_F22},
		{"F23",				EKey::KEY_F23},
		{"F24",				EKey::KEY_F24},
		{"F25",				EKey::KEY_F25},
		{"KP_0",			EKey::KEY_KP_0},
		{"KP_1",			EKey::KEY_KP_1},
		{"KP_2",			EKey::KEY_KP_2},
		{"KP_3",			EKey::KEY_KP_3},
		{"KP_4",			EKey::KEY_KP_4},
		{"KP_5",			EKey::KEY_KP_5},
		{"KP_6",			EKey::KEY_KP_6},
		{"KP_7",			EKey::KEY_KP_7},
		{"KP_8",			EKey::KEY_KP_8},
		{"KP_9",			EKey::KEY_KP_9},
		{"KP_DECIMAL",		EKey::KEY_KP_DECIMAL},
		{"KP_DIVIDE",		EKey::KEY_KP_DIVIDE},
		{"KP_MULTIPLY",		EKey::KEY_KP_MULTIPLY},
		{"KP_SUBTRACT",		EKey::KEY_KP_SUBTRACT},
		{"KP_ADD",			EKey::KEY_KP_ADD},
		{"KP_ENTER",		EKey::KEY_KP_ENTER},
		{"KP_EQUAL",		EKey::KEY_KP_EQUAL},
		{"LEFT_SHIFT",		EKey::KEY_LEFT_SHIFT},
		{"LEFT_CONTROL",	EKey::KEY_LEFT_CONTROL},
		{"LEFT_ALT",		EKey::KEY_LEFT_ALT},
		{"LEFT_SUPER",		EKey::KEY_LEFT_SUPER},
		{"RIGHT_SHIFT",		EKey::KEY_RIGHT_SHIFT},
		{"RIGHT_CONTROL",	EKey::KEY_RIGHT_CONTROL},
		{"RIGHT_ALT",		EKey::KEY_RIGHT_ALT},
		{"RIGHT_SUPER",		EKey::KEY_RIGHT_SUPER},
		{"MENU",			EKey::KEY_MENU}
	});

	p_luaState.new_enum<EMouseButton>("MouseButton", {
		{"BUTTON_1",		EMouseButton::MOUSE_BUTTON_1},
		{"BUTTON_2",		EMouseButton::MOUSE_BUTTON_2},
		{"BUTTON_3",		EMouseButton::MOUSE_BUTTON_3},
		{"BUTTON_4",		EMouseButton::MOUSE_BUTTON_4},
		{"BUTTON_5",		EMouseButton::MOUSE_BUTTON_5},
		{"BUTTON_6",		EMouseButton::MOUSE_BUTTON_6},
		{"BUTTON_7",		EMouseButton::MOUSE_BUTTON_7},
		{"BUTTON_8",		EMouseButton::MOUSE_BUTTON_8},
		{"BUTTON_LEFT",		EMouseButton::MOUSE_BUTTON_LEFT},
		{"BUTTON_RIGHT",	EMouseButton::MOUSE_BUTTON_RIGHT},
		{"BUTTON_MIDDLE",	EMouseButton::MOUSE_BUTTON_MIDDLE},
	});

	p_luaState.new_enum<Cursor::ECursorShape>("CursorShape", {
		{"ARROW",		Cursor::ECursorShape::ARROW},
		{"IBEAM",		Cursor::ECursorShape::IBEAM},
		{"CROSSHAIR",	Cursor::ECursorShape::CROSSHAIR},
		{"HAND",		Cursor::ECursorShape::HAND},
		{"HRESIZE",		Cursor::ECursorShape::HRESIZE},
		{"VRESIZE",		Cursor::ECursorShape::VRESIZE}
	});

	p_luaState.create_named_table("Debug",
		"Log", [](const std::string& p_message) { OVLOG(p_message); },
		"LogInfo", [](const std::string& p_message) { OVLOG_INFO(p_message); },
		"LogWarning", [](const std::string& p_message) { OVLOG_WARNING(p_message); },
		"LogError", [](const std::string& p_message) { OVLOG_ERROR(p_message); }
	);

	// Redirect the standard Lua print() to the engine log: stdout is not
	// visible inside the editor, so prints would otherwise be lost. Arguments
	// are stringified with Lua's own tostring semantics (honouring __tostring
	// metamethods such as Vector3's) and joined with tabs, like stock Lua.
	p_luaState["print"] = [](sol::variadic_args p_args) {
		lua_State* L = p_args.lua_state();
		const int count = static_cast<int>(p_args.size());
		const int base = lua_gettop(L) - count;

		std::string message;
		for (int i = 1; i <= count; ++i)
		{
			const char* str = luaL_tolstring(L, base + i, nullptr);
			if (i > 1) message += '\t';
			message += str ? str : "(null)";
			lua_pop(L, 1);
		}

		OVLOG(message);
	};

	// Global timing information, refreshed by the script engine at the start
	// of every frame (see LuaScriptEngine::OnUpdate). frameCount starts at 0
	// and increments once per rendered frame while scripts are running.
	p_luaState.create_named_table("Time",
		"deltaTime", 0.0f,
		"fixedDeltaTime", 1.0f / 60.0f,
		"elapsedTime", 0.0f,
		"frameCount", 0
	);

	p_luaState.create_named_table("Inputs",
		"GetKeyDown", [](EKey p_key) { return OVSERVICE(InputManager).IsKeyPressed(p_key); },
		"GetKeyUp", [](EKey p_key) { return OVSERVICE(InputManager).IsKeyReleased(p_key); },
		"GetKey", [](EKey p_key) { return OVSERVICE(InputManager).GetKeyState(p_key) == EKeyState::KEY_DOWN; },
		"GetMouseButtonDown", [](EMouseButton p_button) { return OVSERVICE(InputManager).IsMouseButtonPressed(p_button); },
		"GetMouseButtonUp", [](EMouseButton p_button) { return OVSERVICE(InputManager).IsMouseButtonReleased(p_button); },
		"GetMouseButton", [](EMouseButton p_button) { return OVSERVICE(InputManager).GetMouseButtonState(p_button) == EMouseButtonState::MOUSE_DOWN; },
		"GetMousePos", []() { return OvCore::Helpers::InputHelpers::GetMousePosition(); },
		"GetMouseDelta", []() {
			// Frame-to-frame mouse movement, essential for first-person style
			// cameras. Computed here because the input manager only exposes
			// absolute positions. The first call after startup returns (0, 0)
			// to avoid a spike from the default origin.
			static FVector2 lastPos{ 0.0f, 0.0f };
			static bool initialized = false;

			const auto pos = OvCore::Helpers::InputHelpers::GetMousePosition();
			if (!initialized)
			{
				lastPos = pos;
				initialized = true;
				return FVector2(0.0f, 0.0f);
			}

			const auto delta = pos - lastPos;
			lastPos = pos;
			return delta;
		},
		"GetViewportSize", []() { return OvCore::Helpers::InputHelpers::GetViewportSize(); },
		"GetMouseScroll", []() {
			const auto scroll = OVSERVICE(InputManager).GetMouseScroll();
			return FVector2(static_cast<float>(scroll.first), static_cast<float>(scroll.second));
		},
		"LockMouse", []() { return OVSERVICE(Window).SetCursorMode(Cursor::ECursorMode::DISABLED); },
		"UnlockMouse", []() { return OVSERVICE(Window).SetCursorMode(Cursor::ECursorMode::NORMAL); },
		"SetCursorShape", [](Cursor::ECursorShape p_shape) { OVSERVICE(Window).SetCursorShape(p_shape); }
	);

	p_luaState.create_named_table("Scenes",
		"GetCurrentScene", []() -> Scene& { return *OVSERVICE(SceneManager).GetCurrentScene(); },
		"Load", [](const std::string& p_path) { OVSERVICE(SceneManager).LoadAndPlayDelayed(p_path); }
	);

	p_luaState.create_named_table("Resources",
		"GetModel", [](const std::string& p_resPath) { return OVSERVICE(ModelManager).GetResource(p_resPath); },
		"GetShader", [](const std::string& p_resPath) { return OVSERVICE(ShaderManager).GetResource(p_resPath); },
		"GetTexture", [](const std::string& p_resPath) { return OVSERVICE(TextureManager).GetResource(p_resPath); },
		"GetMaterial", [](const std::string& p_resPath) { return OVSERVICE(MaterialManager).GetResource(p_resPath); },
		"GetSound", [](const std::string& p_resPath) { return OVSERVICE(SoundManager).GetResource(p_resPath); }
	);

	p_luaState.create_named_table("Math",
		"RandomInt", [](int p_min, int p_max) { return OvTools::Utils::Random::Generate(p_min, p_max); },
		"RandomFloat", [](float p_min, float p_max) { return OvTools::Utils::Random::Generate(p_min, p_max); },
		"CheckPercentage", [](float p_percentage) { return OvTools::Utils::Random::CheckPercentage(p_percentage); },
		"Lerp", [](float a, float b, float t) -> float { return a + t * (b - a); }
	);

	p_luaState.new_usertype<PhysicsWrapper::RaycastHit>("RaycastHit",
		"FirstResultObject", &PhysicsWrapper::RaycastHit::FirstResultObject,
		"ResultObjects", &PhysicsWrapper::RaycastHit::ResultObjects,
		"HitPoint", &PhysicsWrapper::RaycastHit::HitPoint,
		"HitNormal", &PhysicsWrapper::RaycastHit::HitNormal,
		"HitDistance", &PhysicsWrapper::RaycastHit::HitDistance
	);

	// Distance and filter mask are optional: Physics.Raycast(origin, direction)
	// uses a 100-unit range against all bodies, Physics.Raycast(origin,
	// direction, distance, mask) matches the C++ PhysicsWrapper signature.
	p_luaState.create_named_table("Physics",
		"Raycast", [](const OvMaths::FVector3& p_origin, const OvMaths::FVector3& p_direction, std::optional<float> p_distance, std::optional<int> p_filterMask) {
			return PhysicsWrapper::Raycast(p_origin, p_direction, p_distance.value_or(100.0f), p_filterMask.value_or(-1));
		},
		"SphereCast", [](const OvMaths::FVector3& p_origin, const OvMaths::FVector3& p_direction, float p_radius, std::optional<float> p_distance, std::optional<int> p_filterMask) {
			return PhysicsWrapper::SphereCast(p_origin, p_direction, p_radius, p_distance.value_or(100.0f), p_filterMask.value_or(-1));
		},
		"OverlapSphere", [](const OvMaths::FVector3& p_center, float p_radius, std::optional<int> p_filterMask) {
			return PhysicsWrapper::OverlapSphere(p_center, p_radius, p_filterMask.value_or(-1));
		}
	);
}
