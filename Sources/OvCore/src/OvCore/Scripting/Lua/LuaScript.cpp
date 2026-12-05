/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuaScript.h>
#include <OvCore/Scripting/Lua/LuauBinding.h>

#include <OvCore/ECS/Actor.h>
#include <OvCore/Global/ServiceLocator.h>
#include <OvCore/ResourceManagement/MaterialManager.h>
#include <OvCore/ResourceManagement/ModelManager.h>
#include <OvCore/ResourceManagement/ShaderManager.h>
#include <OvCore/ResourceManagement/SoundManager.h>
#include <OvCore/ResourceManagement/TextureManager.h>
#include <OvCore/SceneSystem/SceneManager.h>

template<>
OvCore::Scripting::LuaScriptBase::TScript() = default;

template<>
OvCore::Scripting::LuaScriptBase::~TScript()
{
	if (m_context.state && m_context.tableRef != LUA_NOREF)
		lua_unref(m_context.state, m_context.tableRef);
}

template<>
bool OvCore::Scripting::LuaScriptBase::IsValid() const
{
	return m_context.state && m_context.tableRef != LUA_NOREF;
}

OvCore::Scripting::LuaScript::LuaScript(lua_State* p_state, int p_tableRef)
{
	m_context.state = p_state;
	m_context.tableRef = p_tableRef;
}

void OvCore::Scripting::LuaScript::SetOwner(OvCore::ECS::Actor& p_owner)
{
	if (!IsValid())
		return;

	lua_State* L = m_context.state;
	lua_getref(L, m_context.tableRef);
	Luau::PushRef(L, &p_owner);
	lua_setfield(L, -2, "owner");
	lua_pop(L, 1);
}

template<>
std::map<std::string, OvCore::Scripting::ScriptPropertyValue> OvCore::Scripting::LuaScriptBase::GetDefaultProperties() const
{
	std::map<std::string, ScriptPropertyValue> properties;

	if (!IsValid())
		return properties;

	lua_State* L = m_context.state;
	lua_getref(L, m_context.tableRef);

	lua_pushnil(L);
	while (lua_next(L, -2))
	{
		if (lua_type(L, -2) == LUA_TSTRING)
		{
			const std::string key = lua_tostring(L, -2);
			if (!key.starts_with('_'))
			{
				switch (lua_type(L, -1))
				{
				case LUA_TBOOLEAN:
					properties[key] = static_cast<bool>(lua_toboolean(L, -1));
					break;
				case LUA_TNUMBER:
					properties[key] = static_cast<double>(lua_tonumber(L, -1));
					break;
				case LUA_TSTRING:
					properties[key] = std::string(lua_tostring(L, -1));
					break;
				case LUA_TUSERDATA:
					if (Luau::Is<AssetRef>(L, -1))
						properties[key] = Luau::To<AssetRef>(L, -1);
					else if (Luau::Is<ActorRef>(L, -1))
						properties[key] = Luau::To<ActorRef>(L, -1);
					break;
				default:
					break;
				}
			}
		}

		lua_pop(L, 1);
	}

	lua_pop(L, 1);
	return properties;
}

template<>
std::optional<OvCore::Scripting::ScriptPropertyValue> OvCore::Scripting::LuaScriptBase::GetProperty(const std::string& p_key) const
{
	if (!IsValid())
		return std::nullopt;

	lua_State* L = m_context.state;
	lua_getref(L, m_context.tableRef);
	lua_getfield(L, -1, p_key.c_str());

	std::optional<ScriptPropertyValue> result;

	switch (lua_type(L, -1))
	{
	case LUA_TBOOLEAN:
		result = static_cast<bool>(lua_toboolean(L, -1));
		break;
	case LUA_TNUMBER:
		result = static_cast<double>(lua_tonumber(L, -1));
		break;
	case LUA_TSTRING:
		result = std::string(lua_tostring(L, -1));
		break;
	case LUA_TUSERDATA:
		if (Luau::Is<AssetRef>(L, -1))
			result = Luau::To<AssetRef>(L, -1);
		else if (Luau::Is<ActorRef>(L, -1))
			result = Luau::To<ActorRef>(L, -1);
		break;
	default:
		break;
	}

	lua_pop(L, 2);
	return result;
}

template<>
void OvCore::Scripting::LuaScriptBase::SetProperty(const std::string& p_key, const OvCore::Scripting::ScriptPropertyValue& p_value)
{
	if (!IsValid())
		return;

	lua_State* L = m_context.state;
	lua_getref(L, m_context.tableRef);

	std::visit([&](auto&& v) {
		using T = std::decay_t<decltype(v)>;

		if constexpr (std::is_same_v<T, AssetRef>)
		{
			// Resolve loadable assets to resources. Prefabs stay as AssetRef for Scene::InstantiatePrefab.
			using EFT = OvTools::Utils::PathParser::EFileType;
			if (v.path.empty())
			{
				lua_pushnil(L);
			}
			else
			{
				switch (v.fileType)
				{
				case EFT::MODEL:    Luau::PushValue(L, OvCore::Global::ServiceLocator::Get<OvCore::ResourceManagement::ModelManager>()[v.path]);   break;
				case EFT::TEXTURE:  Luau::PushValue(L, OvCore::Global::ServiceLocator::Get<OvCore::ResourceManagement::TextureManager>()[v.path]); break;
				case EFT::SHADER:   Luau::PushValue(L, OvCore::Global::ServiceLocator::Get<OvCore::ResourceManagement::ShaderManager>()[v.path]);  break;
				case EFT::MATERIAL: Luau::PushValue(L, OvCore::Global::ServiceLocator::Get<OvCore::ResourceManagement::MaterialManager>()[v.path]); break;
				case EFT::SOUND:    Luau::PushValue(L, OvCore::Global::ServiceLocator::Get<OvCore::ResourceManagement::SoundManager>()[v.path]);  break;
				case EFT::PREFAB:   Luau::PushValue(L, v); break;
				default:            lua_pushnil(L); break;
				}
			}
		}
		else if constexpr (std::is_same_v<T, ActorRef>)
		{
			if (v.guid == 0)
			{
				lua_pushnil(L);
			}
			else
			{
				auto* scene = OvCore::Global::ServiceLocator::Get<OvCore::SceneSystem::SceneManager>().GetCurrentScene();
				auto* actor = scene ? scene->FindActorByGUID(v.guid) : nullptr;
				if (actor)
					Luau::PushRef(L, actor);
				else
					lua_pushnil(L);
			}
		}
		else
		{
			Luau::PushValue(L, v);
		}
	}, p_value);

	lua_setfield(L, -2, p_key.c_str());
	lua_pop(L, 1);
}
