#include <OvCore/Scripting/Lua/LuaScriptCache.h>
#include <OvCore/Scripting/Lua/LuaProjectConfig.h>
#include <OvCore/Scripting/Lua/LuaCallback.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

static void* Allocator(void*, void* ptr, size_t, size_t newSize)
{
	if (newSize == 0) { std::free(ptr); return nullptr; }
	return std::realloc(ptr, newSize);
}

void BindLuaMath(sol::state&);

struct Actor
{
	int value = 0;
	void Add(int amount) { value += amount; }
};

static void Write(const std::filesystem::path& path, const char* text)
{
	std::ofstream file(path, std::ios::trunc);
	file << text;
	assert(file.good());
}

int main(int argc, char** argv)
{
	assert(argc == 3);
	static_assert(LUA_VERSION_NUM == 505);
	assert(OvCore::Scripting::EscapeJsonString("a\\b\"c\nd") == "a\\\\b\\\"c\\u000ad");
	const auto path = std::filesystem::path(argv[1]) / "behaviour.lua";
	{
		sol::state custom(sol::default_at_panic, &Allocator);
		assert(custom.safe_script("return _VERSION", sol::script_pass_on_error).valid());
	}

	sol::state lua;
	lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::coroutine);
	assert(lua["_VERSION"].get<std::string>() == "Lua 5.5");
	lua.new_usertype<Actor>("Actor", "Add", &Actor::Add, "value", &Actor::value);
	BindLuaMath(lua);
	auto mathResult = lua.safe_script("local a = Vector3.new(1, 2, 3); local b = Vector3.new(3, 2, 1); local c = a + b; assert(c.x == 4 and c.y == 4 and c.z == 4)", sol::script_pass_on_error);
	assert(mathResult.valid());
	// Check that all shipped Lua API-definition scripts still parse in 5.5.
	for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[2]))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".lua")
		{
			auto loaded = lua.load_file(entry.path().string());
			if (!loaded.valid())
			{
				sol::error error = loaded;
				std::cerr << entry.path() << ": " << error.what() << '\n';
				return 1;
			}
		}
	}
	Actor owner;
	lua["owner"] = &owner;
	auto result = lua.safe_script("owner:Add(7); return owner.value", sol::script_pass_on_error);
	assert(result.valid() && result.get<int>() == 7);
	auto failed = lua.safe_script("error('expected')", sol::script_pass_on_error);
	assert(!failed.valid());
	lua.script("co = coroutine.create(function() coroutine.yield(42); return 43 end)");
	auto coresult = lua.safe_script("local ok, n = coroutine.resume(co); assert(ok and n == 42); ok, n = coroutine.resume(co); assert(ok and n == 43)", sol::script_pass_on_error);
	assert(coresult.valid());
	lua.change_gc_mode_incremental(220, 150, 13);
	assert(lua_gc(lua.lua_state(), LUA_GCPARAM, LUA_GCPPAUSE, -1) > 200);
	lua.change_gc_mode_generational(20, 120);
	assert(lua_gc(lua.lua_state(), LUA_GCPARAM, LUA_GCPMINORMUL, -1) > 0);
	lua.collect_garbage();

	// Dispatch resolves every callback dynamically, supports metatables and
	// restores the stack for missing methods, returned values and errors.
	lua.script(R"(
		calls = 0
		callbacks = setmetatable({value = 2}, {__index = function(self, key)
			if key == 'Meta' then return function(self, n) self.value = self.value + n end end
		end})
		function callbacks:Update(n) calls = calls + 1; self.value = self.value + n; return 123, 'ignored' end
		function callbacks:Fail() error('callback failure') end
		callbacks.Bad = false
		callbacks.Callable = setmetatable({}, {__call = function(_, self, n) self.value = self.value + n end})
	)");
	sol::table callbacks = lua["callbacks"];
	const int callbackTop = lua_gettop(lua.lua_state());
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Missing"));
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Update", 5));
	assert(callbacks["value"].get<int>() == 7);
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Meta", 3));
	assert(callbacks["value"].get<int>() == 10);
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Callable", 2));
	assert(callbacks["value"].get<int>() == 12);
	auto callbackError = OvCore::Scripting::InvokeLuaCallback(callbacks, "Fail");
	assert(callbackError && callbackError->find("callback failure") != std::string::npos);
	assert(OvCore::Scripting::InvokeLuaCallback(callbacks, "Bad"));
	lua.script("callbacks.Update = function(self, n) self.value = self.value - n end");
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Update", 4));
	assert(callbacks["value"].get<int>() == 8);
	lua.script("callbacks.Update = nil");
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Update", 1));
	assert(lua_gettop(lua.lua_state()) == callbackTop);

	// Nested invocation must restore only its own stack frame.
	lua["nested"] = [&callbacks]() {
		auto error = OvCore::Scripting::InvokeLuaCallback(callbacks, "Meta", 2);
		assert(!error);
	};
	lua.script("function callbacks:Nested() nested() end");
	assert(!OvCore::Scripting::InvokeLuaCallback(callbacks, "Nested"));
	assert(callbacks["value"].get<int>() == 10);
	assert(lua_gettop(lua.lua_state()) == callbackTop);

	if (std::getenv("OVERLOAD_BENCHMARK"))
	{
		lua.script("bench = { Update = function(self, n) self.value = n end }");
		sol::table bench = lua["bench"];
		constexpr int iterations = 200000;
		using Clock = std::chrono::steady_clock;
		auto measure = [&](bool optimized, const char* name) {
			const auto start = Clock::now();
			for (int i = 0; i < iterations; ++i)
			{
				if (optimized)
				{
					if (OvCore::Scripting::InvokeLuaCallback(bench, name, 1)) std::abort();
				}
				else
				{
					sol::object callback = bench[name];
					if (callback.valid())
					{
						sol::protected_function function = callback;
						auto result = function.call(bench, 1);
						if (!result.valid()) std::abort();
					}
				}
			}
			return std::chrono::duration<double, std::nano>(Clock::now() - start).count() / iterations;
		};
		for (const char* name : {"Update", "Missing"})
		{
			std::array<double, 5> oldTimes{}, newTimes{};
			for (size_t i = 0; i < oldTimes.size(); ++i)
			{
				oldTimes[i] = measure(false, name);
				newTimes[i] = measure(true, name);
			}
			std::sort(oldTimes.begin(), oldTimes.end());
			std::sort(newTimes.begin(), newTimes.end());
			std::cout << "Callback " << name << ": previous " << oldTimes[2]
				<< " ns, optimized " << newTimes[2] << " ns (median of 5)\n";
		}
	}

	OvCore::Scripting::LuaScriptCache cache;
	std::string error;
	Write(path, "return { value = 3, update = function(self) self.value = self.value + 1 end }");
	auto first = cache.Load(lua, path.string(), error);
	assert(first.valid() && error.empty());
	auto second = cache.Load(lua, path.string(), error);
	assert(second.valid() && error.empty());
	sol::protected_function update = first["update"];
	assert(update(first).valid());
	assert(first["value"].get<int>() == 4 && second["value"].get<int>() == 3);
	const int top = lua_gettop(lua.lua_state());
	for (int i = 0; i < 1000; ++i)
	{
		auto table = cache.Load(lua, path.string(), error);
		assert(table.valid() && error.empty());
	}
	assert(lua_gettop(lua.lua_state()) == top);
	// An edit of equal length is still detected when the modification time changes.
	const auto beforeEdit = std::filesystem::last_write_time(path);
	Write(path, "return { value = 8, update = function(self) self.value = self.value + 1 end }");
	std::filesystem::last_write_time(path, beforeEdit + std::chrono::seconds(2));
	auto sameSize = cache.Load(lua, path.string(), error);
	assert(sameSize.valid() && sameSize["value"].get<int>() == 8);
	// Even equal-length edits with an unchanged timestamp must invalidate the cache.
	const auto fixedTime = std::filesystem::last_write_time(path);
	Write(path, "return { value = 9, update = function(self) self.value = self.value + 1 end }");
	std::filesystem::last_write_time(path, fixedTime);
	auto sameMetadata = cache.Load(lua, path.string(), error);
	assert(sameMetadata.valid() && sameMetadata["value"].get<int>() == 9);
	Write(path, "return { value = 98765 }");
	auto changed = cache.Load(lua, path.string(), error);
	assert(changed.valid() && changed["value"].get<int>() == 98765);
	Write(path, "this is not valid Lua !!!");
	assert(!cache.Load(lua, path.string(), error).valid() && !error.empty());
	Write(path, "error('runtime error')");
	assert(!cache.Load(lua, path.string(), error).valid() && !error.empty());
	Write(path, "return 10");
	assert(!cache.Load(lua, path.string(), error).valid() && !error.empty());
	std::filesystem::remove(path);
	assert(!cache.Load(lua, path.string(), error).valid() && !error.empty());
	std::cout << "Lua 5.5 and sol2 regression tests passed.\n";
}
