/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvCore/Scripting/Lua/LuauBinding.h>

#include <cstring>

namespace OvCore::Scripting::Luau
{
	namespace
	{
		/**
		* Destructor attached to every userdata created by this layer. It invokes
		* the per-value deleter when the binding owns the stored object.
		*/
		void UserdataDtor(lua_State*, void* p_data)
		{
			auto* header = static_cast<UserdataHeader*>(p_data);
			if (header && header->dtor)
			{
				header->dtor(header->owner ? header->owner : header->ptr);
				header->ptr = nullptr;
				header->owner = nullptr;
				header->dtor = nullptr;
			}
		}

		void* NewUserdata(lua_State* p_state, void* p_ptr, void* p_owner, void (*p_dtor)(void*))
		{
			auto* header = static_cast<UserdataHeader*>(
				lua_newuserdatadtor(p_state, sizeof(UserdataHeader), &UserdataDtor));
			header->ptr = p_ptr;
			header->owner = p_owner;
			header->dtor = p_dtor;
			return header;
		}

		int IndexThunk(lua_State* p_state)
		{
			// Stack: [1] userdata, [2] key
			lua_pushvalue(p_state, 2);
			lua_rawget(p_state, lua_upvalueindex(1));
			if (!lua_isnil(p_state, -1))
				return 1;

			lua_pop(p_state, 1);

			lua_pushvalue(p_state, 2);
			lua_rawget(p_state, lua_upvalueindex(2));
			if (!lua_isnil(p_state, -1))
			{
				lua_pushvalue(p_state, 1);
				lua_call(p_state, 1, 1);
				return 1;
			}

			lua_pop(p_state, 1);

			lua_pushvalue(p_state, lua_upvalueindex(3));
			if (!lua_isnil(p_state, -1))
			{
				lua_getfield(p_state, -1, "__index");
				lua_remove(p_state, -2);
				if (!lua_isnil(p_state, -1))
				{
					lua_pushvalue(p_state, 1);
					lua_pushvalue(p_state, 2);
					lua_call(p_state, 2, 1);
					return 1;
				}
				lua_pop(p_state, 1);
			}
			else
			{
				lua_pop(p_state, 1);
			}

			lua_pushnil(p_state);
			return 1;
		}

		int NewIndexThunk(lua_State* p_state)
		{
			// Stack: [1] userdata, [2] key, [3] value
			lua_pushvalue(p_state, 2);
			lua_rawget(p_state, lua_upvalueindex(1));
			if (!lua_isnil(p_state, -1))
			{
				lua_pushvalue(p_state, 1);
				lua_pushvalue(p_state, 3);
				lua_call(p_state, 2, 0);
				return 0;
			}

			lua_pop(p_state, 1);

			lua_pushvalue(p_state, lua_upvalueindex(2));
			if (!lua_isnil(p_state, -1))
			{
				lua_getfield(p_state, -1, "__newindex");
				lua_remove(p_state, -2);
				if (!lua_isnil(p_state, -1))
				{
					lua_pushvalue(p_state, 1);
					lua_pushvalue(p_state, 2);
					lua_pushvalue(p_state, 3);
					lua_call(p_state, 3, 0);
					return 0;
				}
				lua_pop(p_state, 1);
			}
			else
			{
				lua_pop(p_state, 1);
			}

			if (lua_type(p_state, 2) == LUA_TSTRING)
			{
				luaL_error(p_state, "'%s' is not a writable field", lua_tostring(p_state, 2));
				return 0;
			}

			luaL_error(p_state, "attempt to index a non-table value");
			return 0;
		}
	}

	void PushReference(lua_State* p_state, void* p_ptr, const char* p_type)
	{
		NewUserdata(p_state, p_ptr, nullptr, nullptr);

		PushMetatable(p_state, p_type);
		if (lua_istable(p_state, -1))
			lua_setmetatable(p_state, -2);
		else
			lua_pop(p_state, 1);
	}

	void PushOwnedValue(lua_State* p_state, void* p_ptr, const char* p_type, void (*p_dtor)(void*))
	{
		NewUserdata(p_state, p_ptr, nullptr, p_dtor);

		PushMetatable(p_state, p_type);
		if (lua_istable(p_state, -1))
			lua_setmetatable(p_state, -2);
		else
			lua_pop(p_state, 1);
	}

	void PushOwnedReference(lua_State* p_state, void* p_ptr, void* p_owner, const char* p_type,
		void (*p_dtor)(void*))
	{
		NewUserdata(p_state, p_ptr, p_owner, p_dtor);

		PushMetatable(p_state, p_type);
		if (lua_istable(p_state, -1))
			lua_setmetatable(p_state, -2);
		else
			lua_pop(p_state, 1);
	}

	void PushMetatable(lua_State* p_state, const char* p_type)
	{
		luaL_getmetatable(p_state, p_type);
	}

	bool HasUserdataBase(lua_State* p_state, int p_index, const char* p_type)
	{
		if (!lua_getmetatable(p_state, p_index))
			return false;

		bool found = false;
		for (;;)
		{
			lua_getfield(p_state, -1, "__type");
			const char* typeName = lua_tostring(p_state, -1);
			lua_pop(p_state, 1);

			if (typeName && std::strcmp(typeName, p_type) == 0)
			{
				found = true;
				break;
			}

			lua_getfield(p_state, -1, "__base");
			if (!lua_istable(p_state, -1))
			{
				lua_pop(p_state, 1);
				break;
			}

			// Replace the current metatable by its base, keeping the walk going.
			lua_remove(p_state, -2);
		}

		lua_pop(p_state, 1); // metatable (current or last base)
		return found;
	}

	void PushTable(lua_State* p_state, const char* p_name)
	{
		lua_newtable(p_state);
		lua_pushvalue(p_state, -1);
		lua_setglobal(p_state, p_name);
	}

	ClassBuilderBase::ClassBuilderBase(lua_State* p_state, const char* p_name, const char* p_baseName) :
		m_state(p_state), m_name(p_name), m_baseName(p_baseName)
	{
		lua_newtable(m_state);
		m_classRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);

		lua_newtable(m_state);
		m_methodsRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);

		lua_newtable(m_state);
		m_gettersRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);

		lua_newtable(m_state);
		m_settersRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);

		lua_newtable(m_state);
		m_metasRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);
	}

	ClassBuilderBase::~ClassBuilderBase()
	{
		if (!m_registered)
			Register();
	}

	void ClassBuilderBase::StoreIn(int p_ref, const char* p_name)
	{
		lua_getref(m_state, p_ref);
		const int tableIndex = lua_absindex(m_state, -1);
		lua_pushvalue(m_state, -2); // value stored below the destination table
		lua_setfield(m_state, tableIndex, p_name);
		lua_pop(m_state, 2);
	}

	void ClassBuilderBase::SetCtor(lua_CFunction p_thunk)
	{
		lua_pushcfunction(m_state, p_thunk, "new");
		m_ctorRef = lua_ref(m_state, -1);
		lua_pop(m_state, 1);
	}

	void ClassBuilderBase::Register()
	{
		if (m_registered)
			return;

		m_registered = true;

		lua_State* L = m_state;
		luaL_newmetatable(L, m_name);
		const int metatableIndex = lua_absindex(L, -1);

		lua_pushstring(L, m_name);
		lua_setfield(L, metatableIndex, "__type");

		bool hasBase = false;
		if (m_baseName)
		{
			luaL_getmetatable(L, m_baseName);
			if (lua_istable(L, -1))
			{
				lua_pushvalue(L, -1);
				lua_setfield(L, metatableIndex, "__base");
				hasBase = true;
				lua_pop(L, 1);
			}
			else
			{
				lua_pop(L, 1);
			}
		}

		// __index
		lua_getref(L, m_methodsRef);
		lua_getref(L, m_gettersRef);
		if (hasBase)
			luaL_getmetatable(L, m_baseName);
		else
			lua_pushnil(L);
		lua_pushcclosure(L, &IndexThunk, "__index", 3);
		lua_setfield(L, metatableIndex, "__index");

		// __newindex
		lua_getref(L, m_settersRef);
		if (hasBase)
			luaL_getmetatable(L, m_baseName);
		else
			lua_pushnil(L);
		lua_pushcclosure(L, &NewIndexThunk, "__newindex", 2);
		lua_setfield(L, metatableIndex, "__newindex");

		// Metamethods added through ClassBuilder::Meta
		lua_getref(L, m_metasRef);
		const int metasIndex = lua_absindex(L, -1);
		lua_pushnil(L);
		while (lua_next(L, metasIndex))
		{
			lua_pushvalue(L, -2);
			lua_pushvalue(L, -2);
			lua_settable(L, metatableIndex);
			lua_pop(L, 1);
		}
		lua_pop(L, 1);

		// Callable type table (Type(...) and Type.new(...))
		lua_getref(L, m_classRef);
		const int classIndex = lua_absindex(L, -1);

		lua_newtable(L);
		const int classMetatableIndex = lua_absindex(L, -1);

		lua_getref(L, m_methodsRef);
		lua_setfield(L, classMetatableIndex, "__index");

		if (m_ctorRef != LUA_NOREF)
		{
			lua_getref(L, m_ctorRef);
			lua_pushvalue(L, -1);
			lua_setfield(L, classIndex, "new");
			lua_setfield(L, classMetatableIndex, "__call");
		}

		lua_setmetatable(L, classIndex);
		lua_setglobal(L, m_name);

		lua_pop(L, 1); // metatable
	}
}
