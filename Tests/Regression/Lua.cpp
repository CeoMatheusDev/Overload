#include <OvCore/Scripting/Lua/LuaScriptCache.h>
#include <OvCore/Scripting/Lua/LuaProjectConfig.h>
#include <OvCore/Scripting/Lua/LuaCallback.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include <luacode.h>

void BindLuaMath(lua_State*);

namespace
{
	void* Allocator(void*, void* ptr, size_t, size_t newSize)
	{
		if (newSize == 0) { std::free(ptr); return nullptr; }
		return std::realloc(ptr, newSize);
	}

	void Write(const std::filesystem::path& path, const char* text)
	{
		std::ofstream file(path, std::ios::trunc);
		file << text;
		assert(file.good());
	}

	bool Run(lua_State* L, const char* name, const char* source)
	{
		lua_CompileOptions options{};
		options.optimizationLevel = 1;
		options.debugLevel = 1;

		size_t size = 0;
		char* bytecode = luau_compile(source, std::strlen(source), &options, &size);
		if (!bytecode)
		{
			std::cerr << name << ": compile allocation failed\n";
			return false;
		}

		const int status = luau_load(L, name, bytecode, size, 0);
		std::free(bytecode);

		if (status != LUA_OK)
		{
			std::cerr << name << ": " << lua_tostring(L, -1) << '\n';
			lua_pop(L, 1);
			return false;
		}

		if (lua_pcall(L, 0, 0, 0) != LUA_OK)
		{
			std::cerr << name << ": " << lua_tostring(L, -1) << '\n';
			lua_pop(L, 1);
			return false;
		}

		return true;
	}

	bool Parses(lua_State* L, const std::filesystem::path& path)
	{
		std::ifstream input(path, std::ios::binary);
		std::string contents{ std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>() };

		lua_CompileOptions options{};
		options.optimizationLevel = 0;
		options.debugLevel = 0;

		size_t size = 0;
		char* bytecode = luau_compile(contents.data(), contents.size(), &options, &size);
		if (!bytecode)
		{
			std::cerr << path << ": compile allocation failed\n";
			return false;
		}

		const int status = luau_load(L, path.string().c_str(), bytecode, size, 0);
		std::free(bytecode);

		if (status != LUA_OK)
		{
			std::cerr << path << ": " << lua_tostring(L, -1) << '\n';
			lua_pop(L, 1);
			return false;
		}

		lua_pop(L, 1); // chunk
		return true;
	}

	int RefGlobal(lua_State* L, const char* name)
	{
		lua_getglobal(L, name);
		const int ref = lua_ref(L, -1);
		lua_pop(L, 1);
		return ref;
	}

	int GetIntField(lua_State* L, int ref, const char* key)
	{
		lua_getref(L, ref);
		lua_getfield(L, -1, key);
		const int value = static_cast<int>(lua_tointeger(L, -1));
		lua_pop(L, 2);
		return value;
	}

	int g_nestedTableRef = LUA_NOREF;

	int NestedCallback(lua_State* L)
	{
		auto error = OvCore::Scripting::InvokeLuaCallback(L, g_nestedTableRef, "Meta", 2);
		assert(!error);
		return 0;
	}
}

int main(int argc, char** argv)
{
	assert(argc == 3);
	assert(OvCore::Scripting::EscapeJsonString("a\\b\"c\nd") == "a\\\\b\\\"c\\u000ad");

	// A custom allocator must be honoured by the Luau state.
	{
		lua_State* state = lua_newstate(&Allocator, nullptr);
		assert(state != nullptr);
		luaL_openlibs(state);
		assert(Run(state, "allocator", "local t = {} for i = 1, 100 do t[i] = i end"));
		lua_close(state);
	}

	lua_State* L = luaL_newstate();
	assert(L != nullptr);
	luaL_openlibs(L);
	BindLuaMath(L);

	// The bindings must expose Luau's own standard libraries and the Overload
	// math types.
	assert(Run(L, "math", R"LUAU(
		assert(type(string.upper) == 'function')
		assert(type(table.concat) == 'function')
		assert(type(utf8.len) == 'function')
		assert(type(math.sqrt) == 'function')
		assert(type(bit32.band) == 'function')
		assert(type(buffer.create) == 'function')
		assert(type(coroutine.create) == 'function')
		assert(type(debug.traceback) == 'function')

		local a = Vector3(1, 2, 3)
		local b = Vector3(3, 2, 1)
		local c = a + b
		assert(c.x == 4 and c.y == 4 and c.z == 4)

		local v = Vector3(1, 2, 3)
		assert(math.abs(v:Length() - math.sqrt(14)) < 1e-6)
		assert(Vector3.Dot(v, Vector3(1, 2, 3)) == 14)
		assert((v * 2).z == 6)
		assert((-v).x == -1)
		v.x = 10
		assert(v.x == 10)

		local m = Matrix3(2)
		assert(m:Get(0, 0) == 2)
		m:Set(0, 0, 7)
		assert(m:Get(0, 0) == 7)

		local q = Quaternion(0, 0, 0, 1)
		assert(q.w == 1)
		local rotated = q * Vector3(1, 0, 0)
		assert(math.abs(rotated.x - 1) < 1e-6)

		-- Exercise the userdata destructor path.
		local collected = {}
		for i = 1, 20000 do collected = Vector3(i, i, i) end
		assert(collected.x == 20000)
	)LUAU"));

	// Every shipped Lua API-definition script must still parse as Luau.
	for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[2]))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".lua")
		{
			if (!Parses(L, entry.path()))
				return 1;
		}
	}

	assert(Run(L, "callbacks", R"LUAU(
		callbacks = setmetatable({value = 2}, {__index = function(self, key)
			if key == 'Meta' then return function(self, n) self.value = self.value + n end end
		end})
		function callbacks:Update(n) self.value = self.value + n; return 123, 'ignored' end
		function callbacks:Fail() error('callback failure') end
		callbacks.Bad = false
		callbacks.Callable = setmetatable({}, {__call = function(_, self, n) self.value = self.value + n end})
	)LUAU"));

	const int callbacks = RefGlobal(L, "callbacks");
	const int callbackTop = lua_gettop(L);

	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Missing"));
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Update", 5));
	assert(GetIntField(L, callbacks, "value") == 7);
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Meta", 3));
	assert(GetIntField(L, callbacks, "value") == 10);
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Callable", 2));
	assert(GetIntField(L, callbacks, "value") == 12);

	auto callbackError = OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Fail");
	assert(callbackError && callbackError->find("callback failure") != std::string::npos);
	assert(OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Bad"));

	assert(Run(L, "dynamic", "callbacks.Update = function(self, n) self.value = self.value - n end"));
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Update", 4));
	assert(GetIntField(L, callbacks, "value") == 8);

	assert(Run(L, "dynamic-remove", "callbacks.Update = nil"));
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Update", 1));

	// Nested invocation must restore only its own stack frame.
	g_nestedTableRef = callbacks;
	lua_pushcfunction(L, &NestedCallback, "nested");
	lua_setglobal(L, "nested");
	assert(Run(L, "nested-call", "function callbacks:Nested() nested() end"));
	assert(!OvCore::Scripting::InvokeLuaCallback(L, callbacks, "Nested"));
	assert(GetIntField(L, callbacks, "value") == 10);
	assert(lua_gettop(L) == callbackTop);

	// Coroutines use Luau's own library.
	assert(Run(L, "coroutine", R"LUAU(
		co = coroutine.create(function() coroutine.yield(42); return 43 end)
		local ok, n = coroutine.resume(co)
		assert(ok and n == 42)
		ok, n = coroutine.resume(co)
		assert(ok and n == 43)
	)LUAU"));

	lua_gc(L, LUA_GCCOLLECT, 0);

	// Script cache: compilation caching, reload detection and error handling.
	const auto path = std::filesystem::path(argv[1]) / "behaviour.lua";
	OvCore::Scripting::LuaScriptCache cache;
	std::string error;

	Write(path, "return { value = 3, update = function(self) self.value = self.value + 1 end }");
	const int first = cache.Load(L, path.string(), error);
	assert(first != LUA_NOREF && error.empty());
	const int second = cache.Load(L, path.string(), error);
	assert(second != LUA_NOREF && error.empty());

	lua_getref(L, first);
	lua_getfield(L, -1, "update");
	lua_pushvalue(L, -2);
	assert(lua_pcall(L, 1, 0, 0) == LUA_OK);
	lua_getfield(L, -1, "value");
	assert(lua_tointeger(L, -1) == 4);
	lua_pop(L, 2);
	assert(GetIntField(L, second, "value") == 3);

	const int top = lua_gettop(L);
	for (int i = 0; i < 1000; ++i)
	{
		const int ref = cache.Load(L, path.string(), error);
		assert(ref != LUA_NOREF && error.empty());
		lua_unref(L, ref);
	}
	assert(lua_gettop(L) == top);

	// An edit of equal length is still detected when the modification time changes.
	const auto beforeEdit = std::filesystem::last_write_time(path);
	Write(path, "return { value = 8, update = function(self) self.value = self.value + 1 end }");
	std::filesystem::last_write_time(path, beforeEdit + std::chrono::seconds(2));
	const int sameSize = cache.Load(L, path.string(), error);
	assert(sameSize != LUA_NOREF && GetIntField(L, sameSize, "value") == 8);
	lua_unref(L, sameSize);

	// Even equal-length edits with an unchanged timestamp must invalidate the cache.
	const auto fixedTime = std::filesystem::last_write_time(path);
	Write(path, "return { value = 9, update = function(self) self.value = self.value + 1 end }");
	std::filesystem::last_write_time(path, fixedTime);
	const int sameMetadata = cache.Load(L, path.string(), error);
	assert(sameMetadata != LUA_NOREF && GetIntField(L, sameMetadata, "value") == 9);
	lua_unref(L, sameMetadata);

	Write(path, "return { value = 98765 }");
	const int changed = cache.Load(L, path.string(), error);
	assert(changed != LUA_NOREF && GetIntField(L, changed, "value") == 98765);
	lua_unref(L, changed);

	Write(path, "this is not valid Lua !!!");
	assert(cache.Load(L, path.string(), error) == LUA_NOREF && !error.empty());

	Write(path, "error('runtime error')");
	assert(cache.Load(L, path.string(), error) == LUA_NOREF && !error.empty());

	Write(path, "return 10");
	assert(cache.Load(L, path.string(), error) == LUA_NOREF && !error.empty());

	std::filesystem::remove(path);
	assert(cache.Load(L, path.string(), error) == LUA_NOREF && !error.empty());

	lua_unref(L, first);
	lua_unref(L, second);
	lua_unref(L, callbacks);
	lua_close(L);

	std::cout << "Luau and scripting binding regression tests passed.\n";
}
