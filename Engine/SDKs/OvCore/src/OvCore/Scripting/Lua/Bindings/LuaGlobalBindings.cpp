/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>
#include <string>

#include <OvDebug/Logger.h>
#include <OvMaths/FVector2.h>
#include <OvMaths/FVector3.h>
#include <OvTools/Utils/PathParser.h>
#include <OvTools/Utils/Random.h>

#include <OvCore/ECS/Actor.h>
#include <OvCore/ECS/Components/Behaviour.h>
#include <OvCore/ECS/PhysicsWrapper.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/Helpers/InputHelpers.h>
#include <OvCore/Resources/Material.h>
#include <OvCore/SceneSystem/SceneManager.h>
#include <OvCore/ResourceManagement/MaterialManager.h>
#include <OvCore/ResourceManagement/ModelManager.h>
#include <OvCore/ResourceManagement/ShaderManager.h>
#include <OvCore/ResourceManagement/SoundManager.h>
#include <OvCore/ResourceManagement/TextureManager.h>
#include <OvCore/Scripting/Common/ScriptPropertyValue.h>
#include <OvCore/Scripting/Lua/LuauBinding.h>

#include <OvPhysics/Entities/PhysicalObject.h>

#include <OvWindowing/Cursor/ECursorMode.h>
#include <OvWindowing/Cursor/ECursorShape.h>
#include <OvWindowing/Inputs/EMouseButton.h>
#include <OvWindowing/Inputs/EMouseButtonState.h>
#include <OvWindowing/Inputs/EKey.h>
#include <OvWindowing/Inputs/EKeyState.h>
#include <OvWindowing/Inputs/InputManager.h>
#include <OvWindowing/Window.h>

namespace baregl { class Texture; }

void BindLuaGlobal(lua_State* p_luaState)
{
	using namespace OvWindowing;
	using namespace OvWindowing::Inputs;
	using namespace OvMaths;
	using namespace OvCore::Scripting;
	using namespace OvCore::ECS;
	using namespace OvCore::SceneSystem;
	using namespace OvCore::ResourceManagement;
	using OvCore::Scripting::Luau::Class;
	using OvCore::Scripting::Luau::Overload;
	using OvCore::Scripting::Luau::RegisterEnum;
	using OvCore::Scripting::Luau::RegisterOpaque;

	// Engine owned types that scripts only pass around. They are registered so
	// the binding layer can recognise them when they come back as arguments.
	RegisterOpaque<OvRendering::Resources::Model>(p_luaState, "_OvModel");
	RegisterOpaque<OvRendering::Resources::Texture>(p_luaState, "_OvTexture");
	RegisterOpaque<OvRendering::Resources::Shader>(p_luaState, "_OvShader");
	RegisterOpaque<OvCore::Resources::Material>(p_luaState, "_OvMaterial");
	RegisterOpaque<OvAudio::Resources::Sound>(p_luaState, "_OvSound");
	RegisterOpaque<OvCore::ECS::Components::Behaviour>(p_luaState, "_Behaviour");
	RegisterOpaque<baregl::Texture>(p_luaState, "_OvBackendTexture");

	// Asset reference type, used in script local tables to declare asset properties.
	// The inspector renders an asset picker for any field initialised with one of the
	// factory functions below (Model(), Texture(), Shader(), Material(), Sound(), Prefab()).
	Class<AssetRef>(p_luaState, "AssetRef")
		.Field("path", &AssetRef::path);

	using EFT = OvTools::Utils::PathParser::EFileType;
	Luau::SetGlobal(p_luaState, "Model", []() { return AssetRef{ EFT::MODEL, "" }; });
	Luau::SetGlobal(p_luaState, "Texture", []() { return AssetRef{ EFT::TEXTURE, "" }; });
	Luau::SetGlobal(p_luaState, "Shader", []() { return AssetRef{ EFT::SHADER, "" }; });
	Luau::SetGlobal(p_luaState, "Material", []() { return AssetRef{ EFT::MATERIAL, "" }; });
	Luau::SetGlobal(p_luaState, "Sound", []() { return AssetRef{ EFT::SOUND, "" }; });
	Luau::SetGlobal(p_luaState, "Prefab", []() { return AssetRef{ EFT::PREFAB, "" }; });

	// ActorRef is a C++-only internal sentinel type. It is registered so that the
	// inspector can identify it. The Lua-visible factory is named "Actor" and
	// overrides the non-callable Actor usertype with a factory lambda.
	Class<ActorRef>(p_luaState, "_ActorRef")
		.Field("guid", &ActorRef::guid);

	Luau::SetGlobal(p_luaState, "Actor", []() { return ActorRef{ 0 }; });

	Class<Scene>(p_luaState, "Scene")
		.Method("FindActorByName", &Scene::FindActorByName)
		.Method("FindActorByTag", &Scene::FindActorByTag)
		.Method("FindActorsByName", &Scene::FindActorsByName)
		.Method("FindActorsByTag", &Scene::FindActorsByTag)
		.Method("CreateActor", Overload(
			static_cast<Actor& (Scene::*)()>(&Scene::CreateActor),
			static_cast<Actor& (Scene::*)(const std::string&, const std::string&)>(&Scene::CreateActor)))
		.Method("InstantiatePrefab", Overload(
			[](Scene& p_scene, const AssetRef& p_prefab) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path);
			},
			[](Scene& p_scene, const AssetRef& p_prefab, Actor& p_parent) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path, p_parent);
			}));

	RegisterEnum<EKey>(p_luaState, "Key", {
		{ "UNKNOWN", EKey::KEY_UNKNOWN },
		{ "SPACE", EKey::KEY_SPACE },
		{ "APOSTROPHE", EKey::KEY_APOSTROPHE },
		{ "COMMA", EKey::KEY_COMMA },
		{ "MINUS", EKey::KEY_MINUS },
		{ "PERIOD", EKey::KEY_PERIOD },
		{ "SLASH", EKey::KEY_SLASH },
		{ "ALPHA_0", EKey::KEY_0 },
		{ "ALPHA_1", EKey::KEY_1 },
		{ "ALPHA_2", EKey::KEY_2 },
		{ "ALPHA_3", EKey::KEY_3 },
		{ "ALPHA_4", EKey::KEY_4 },
		{ "ALPHA_5", EKey::KEY_5 },
		{ "ALPHA_6", EKey::KEY_6 },
		{ "ALPHA_7", EKey::KEY_7 },
		{ "ALPHA_8", EKey::KEY_8 },
		{ "ALPHA_9", EKey::KEY_9 },
		{ "SEMICOLON", EKey::KEY_SEMICOLON },
		{ "EQUAL", EKey::KEY_EQUAL },
		{ "A", EKey::KEY_A },
		{ "B", EKey::KEY_B },
		{ "C", EKey::KEY_C },
		{ "D", EKey::KEY_D },
		{ "E", EKey::KEY_E },
		{ "F", EKey::KEY_F },
		{ "G", EKey::KEY_G },
		{ "H", EKey::KEY_H },
		{ "I", EKey::KEY_I },
		{ "J", EKey::KEY_J },
		{ "K", EKey::KEY_K },
		{ "L", EKey::KEY_L },
		{ "M", EKey::KEY_M },
		{ "N", EKey::KEY_N },
		{ "O", EKey::KEY_O },
		{ "P", EKey::KEY_P },
		{ "Q", EKey::KEY_Q },
		{ "R", EKey::KEY_R },
		{ "S", EKey::KEY_S },
		{ "T", EKey::KEY_T },
		{ "U", EKey::KEY_U },
		{ "V", EKey::KEY_V },
		{ "W", EKey::KEY_W },
		{ "X", EKey::KEY_X },
		{ "Y", EKey::KEY_Y },
		{ "Z", EKey::KEY_Z },
		{ "LEFT_BRACKET", EKey::KEY_LEFT_BRACKET },
		{ "BACKSLASH", EKey::KEY_BACKSLASH },
		{ "RIGHT_BRACKET", EKey::KEY_RIGHT_BRACKET },
		{ "GRAVE_ACCENT", EKey::KEY_GRAVE_ACCENT },
		{ "WORLD_1", EKey::KEY_WORLD_1 },
		{ "WORLD_2", EKey::KEY_WORLD_2 },
		{ "ESCAPE", EKey::KEY_ESCAPE },
		{ "ENTER", EKey::KEY_ENTER },
		{ "TAB", EKey::KEY_TAB },
		{ "BACKSPACE", EKey::KEY_BACKSPACE },
		{ "INSERT", EKey::KEY_INSERT },
		{ "DELETE", EKey::KEY_DELETE },
		{ "RIGHT", EKey::KEY_RIGHT },
		{ "LEFT", EKey::KEY_LEFT },
		{ "DOWN", EKey::KEY_DOWN },
		{ "UP", EKey::KEY_UP },
		{ "PAGE_UP", EKey::KEY_PAGE_UP },
		{ "PAGE_DOWN", EKey::KEY_PAGE_DOWN },
		{ "HOME", EKey::KEY_HOME },
		{ "END", EKey::KEY_END },
		{ "CAPS_LOCK", EKey::KEY_CAPS_LOCK },
		{ "SCROLL_LOCK", EKey::KEY_SCROLL_LOCK },
		{ "NUM_LOCK", EKey::KEY_NUM_LOCK },
		{ "PRINT_SCREEN", EKey::KEY_PRINT_SCREEN },
		{ "PAUSE", EKey::KEY_PAUSE },
		{ "F1", EKey::KEY_F1 }, { "F2", EKey::KEY_F2 }, { "F3", EKey::KEY_F3 }, { "F4", EKey::KEY_F4 },
		{ "F5", EKey::KEY_F5 }, { "F6", EKey::KEY_F6 }, { "F7", EKey::KEY_F7 }, { "F8", EKey::KEY_F8 },
		{ "F9", EKey::KEY_F9 }, { "F10", EKey::KEY_F10 }, { "F11", EKey::KEY_F11 }, { "F12", EKey::KEY_F12 },
		{ "F13", EKey::KEY_F13 }, { "F14", EKey::KEY_F14 }, { "F15", EKey::KEY_F15 }, { "F16", EKey::KEY_F16 },
		{ "F17", EKey::KEY_F17 }, { "F18", EKey::KEY_F18 }, { "F19", EKey::KEY_F19 }, { "F20", EKey::KEY_F20 },
		{ "F21", EKey::KEY_F21 }, { "F22", EKey::KEY_F22 }, { "F23", EKey::KEY_F23 }, { "F24", EKey::KEY_F24 },
		{ "F25", EKey::KEY_F25 },
		{ "KP_0", EKey::KEY_KP_0 }, { "KP_1", EKey::KEY_KP_1 }, { "KP_2", EKey::KEY_KP_2 }, { "KP_3", EKey::KEY_KP_3 },
		{ "KP_4", EKey::KEY_KP_4 }, { "KP_5", EKey::KEY_KP_5 }, { "KP_6", EKey::KEY_KP_6 }, { "KP_7", EKey::KEY_KP_7 },
		{ "KP_8", EKey::KEY_KP_8 }, { "KP_9", EKey::KEY_KP_9 },
		{ "KP_DECIMAL", EKey::KEY_KP_DECIMAL },
		{ "KP_DIVIDE", EKey::KEY_KP_DIVIDE },
		{ "KP_MULTIPLY", EKey::KEY_KP_MULTIPLY },
		{ "KP_SUBTRACT", EKey::KEY_KP_SUBTRACT },
		{ "KP_ADD", EKey::KEY_KP_ADD },
		{ "KP_ENTER", EKey::KEY_KP_ENTER },
		{ "KP_EQUAL", EKey::KEY_KP_EQUAL },
		{ "LEFT_SHIFT", EKey::KEY_LEFT_SHIFT },
		{ "LEFT_CONTROL", EKey::KEY_LEFT_CONTROL },
		{ "LEFT_ALT", EKey::KEY_LEFT_ALT },
		{ "LEFT_SUPER", EKey::KEY_LEFT_SUPER },
		{ "RIGHT_SHIFT", EKey::KEY_RIGHT_SHIFT },
		{ "RIGHT_CONTROL", EKey::KEY_RIGHT_CONTROL },
		{ "RIGHT_ALT", EKey::KEY_RIGHT_ALT },
		{ "RIGHT_SUPER", EKey::KEY_RIGHT_SUPER },
		{ "MENU", EKey::KEY_MENU }
	});

	RegisterEnum<EMouseButton>(p_luaState, "MouseButton", {
		{ "BUTTON_1", EMouseButton::MOUSE_BUTTON_1 },
		{ "BUTTON_2", EMouseButton::MOUSE_BUTTON_2 },
		{ "BUTTON_3", EMouseButton::MOUSE_BUTTON_3 },
		{ "BUTTON_4", EMouseButton::MOUSE_BUTTON_4 },
		{ "BUTTON_5", EMouseButton::MOUSE_BUTTON_5 },
		{ "BUTTON_6", EMouseButton::MOUSE_BUTTON_6 },
		{ "BUTTON_7", EMouseButton::MOUSE_BUTTON_7 },
		{ "BUTTON_8", EMouseButton::MOUSE_BUTTON_8 },
		{ "BUTTON_LEFT", EMouseButton::MOUSE_BUTTON_LEFT },
		{ "BUTTON_RIGHT", EMouseButton::MOUSE_BUTTON_RIGHT },
		{ "BUTTON_MIDDLE", EMouseButton::MOUSE_BUTTON_MIDDLE }
	});

	RegisterEnum<Cursor::ECursorShape>(p_luaState, "CursorShape", {
		{ "ARROW", Cursor::ECursorShape::ARROW },
		{ "IBEAM", Cursor::ECursorShape::IBEAM },
		{ "CROSSHAIR", Cursor::ECursorShape::CROSSHAIR },
		{ "HAND", Cursor::ECursorShape::HAND },
		{ "HRESIZE", Cursor::ECursorShape::HRESIZE },
		{ "VRESIZE", Cursor::ECursorShape::VRESIZE }
	});

	Luau::PushTable(p_luaState, "Debug");
	Luau::SetField(p_luaState, -1, "Log", [](const std::string& p_message) { OVLOG(p_message); });
	Luau::SetField(p_luaState, -1, "LogInfo", [](const std::string& p_message) { OVLOG_INFO(p_message); });
	Luau::SetField(p_luaState, -1, "LogWarning", [](const std::string& p_message) { OVLOG_WARNING(p_message); });
	Luau::SetField(p_luaState, -1, "LogError", [](const std::string& p_message) { OVLOG_ERROR(p_message); });
	lua_pop(p_luaState, 1);

	Luau::PushTable(p_luaState, "Inputs");
	Luau::SetField(p_luaState, -1, "GetKeyDown", [](EKey p_key) { return OVSERVICE(InputManager).IsKeyPressed(p_key); });
	Luau::SetField(p_luaState, -1, "GetKeyUp", [](EKey p_key) { return OVSERVICE(InputManager).IsKeyReleased(p_key); });
	Luau::SetField(p_luaState, -1, "GetKey", [](EKey p_key) { return OVSERVICE(InputManager).GetKeyState(p_key) == EKeyState::KEY_DOWN; });
	Luau::SetField(p_luaState, -1, "GetMouseButtonDown", [](EMouseButton p_button) { return OVSERVICE(InputManager).IsMouseButtonPressed(p_button); });
	Luau::SetField(p_luaState, -1, "GetMouseButtonUp", [](EMouseButton p_button) { return OVSERVICE(InputManager).IsMouseButtonReleased(p_button); });
	Luau::SetField(p_luaState, -1, "GetMouseButton", [](EMouseButton p_button) { return OVSERVICE(InputManager).GetMouseButtonState(p_button) == EMouseButtonState::MOUSE_DOWN; });
	Luau::SetField(p_luaState, -1, "GetMousePos", []() { return OvCore::Helpers::InputHelpers::GetMousePosition(); });
	Luau::SetField(p_luaState, -1, "GetViewportSize", []() { return OvCore::Helpers::InputHelpers::GetViewportSize(); });
	Luau::SetField(p_luaState, -1, "GetMouseScroll", []() {
		const auto scroll = OVSERVICE(InputManager).GetMouseScroll();
		return FVector2(static_cast<float>(scroll.first), static_cast<float>(scroll.second));
	});
	Luau::SetField(p_luaState, -1, "LockMouse", []() { return OVSERVICE(Window).SetCursorMode(Cursor::ECursorMode::DISABLED); });
	Luau::SetField(p_luaState, -1, "UnlockMouse", []() { return OVSERVICE(Window).SetCursorMode(Cursor::ECursorMode::NORMAL); });
	Luau::SetField(p_luaState, -1, "SetCursorShape", [](Cursor::ECursorShape p_shape) { OVSERVICE(Window).SetCursorShape(p_shape); });
	lua_pop(p_luaState, 1);

	Luau::PushTable(p_luaState, "Scenes");
	Luau::SetField(p_luaState, -1, "GetCurrentScene", []() -> Scene& { return *OVSERVICE(SceneManager).GetCurrentScene(); });
	Luau::SetField(p_luaState, -1, "Load", [](const std::string& p_path) { OVSERVICE(SceneManager).LoadAndPlayDelayed(p_path); });
	lua_pop(p_luaState, 1);

	Luau::PushTable(p_luaState, "Resources");
	Luau::SetField(p_luaState, -1, "GetModel", [](const std::string& p_resPath) { return OVSERVICE(ModelManager).GetResource(p_resPath); });
	Luau::SetField(p_luaState, -1, "GetShader", [](const std::string& p_resPath) { return OVSERVICE(ShaderManager).GetResource(p_resPath); });
	Luau::SetField(p_luaState, -1, "GetTexture", [](const std::string& p_resPath) { return OVSERVICE(TextureManager).GetResource(p_resPath); });
	Luau::SetField(p_luaState, -1, "GetMaterial", [](const std::string& p_resPath) { return OVSERVICE(MaterialManager).GetResource(p_resPath); });
	Luau::SetField(p_luaState, -1, "GetSound", [](const std::string& p_resPath) { return OVSERVICE(SoundManager).GetResource(p_resPath); });
	lua_pop(p_luaState, 1);

	Luau::PushTable(p_luaState, "Math");
	Luau::SetField(p_luaState, -1, "RandomInt", [](int p_min, int p_max) { return OvTools::Utils::Random::Generate(p_min, p_max); });
	Luau::SetField(p_luaState, -1, "RandomFloat", [](float p_min, float p_max) { return OvTools::Utils::Random::Generate(p_min, p_max); });
	Luau::SetField(p_luaState, -1, "CheckPercentage", [](float p_percentage) { return OvTools::Utils::Random::CheckPercentage(p_percentage); });
	Luau::SetField(p_luaState, -1, "Lerp", [](float a, float b, float t) -> float { return a + t * (b - a); });
	lua_pop(p_luaState, 1);

	Class<PhysicsWrapper::RaycastHit>(p_luaState, "RaycastHit")
		.Field("FirstResultObject", &PhysicsWrapper::RaycastHit::FirstResultObject)
		.Field("ResultObjects", &PhysicsWrapper::RaycastHit::ResultObjects);

	Luau::PushTable(p_luaState, "Physics");
	Luau::SetField(p_luaState, -1, "Raycast", [](const FVector3& p_origin, const FVector3& p_direction, float p_distance) {
		return PhysicsWrapper::Raycast(p_origin, p_direction, p_distance);
	});
	lua_pop(p_luaState, 1);
}
