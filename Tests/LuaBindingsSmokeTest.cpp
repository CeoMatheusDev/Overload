/**
* Standalone smoke test for the Lua math bindings (not part of the premake
* build). It links the real LuaMathBindings translation unit against sol2, a
* locally compiled Lua and the OvMaths sources, then exercises the Lua-facing
* math API: direct-call constructors, equality, and the extra helpers
* (LengthSquared, Normalized, Abs, Quaternion.Identity/LookAt, matrix
* tostring).
*
* Build (from the repository root):
*   mkdir -p /tmp/luaobj
*   for f in Dependencies/lua/src/*.c; do
*     gcc -O1 -IDependencies/lua/include -c "$f" -o "/tmp/luaobj/$(basename "$f" .c).o"
*   done
*   g++ -std=c++20 -O1 -pthread \
*     -ISources/OvMaths/include -ISources/OvTools/include \
*     -IDependencies/sol/include -IDependencies/lua/include \
*     Tests/LuaBindingsSmokeTest.cpp \
*     Sources/OvCore/src/OvCore/Scripting/Lua/Bindings/LuaMathBindings.cpp \
*     $(find Sources/OvMaths/src -name '*.cpp') \
*     /tmp/luaobj/*.o -o /tmp/lua_bindings_smoke_test \
*   && /tmp/lua_bindings_smoke_test
*/

#include <cmath>
#include <cstdio>
#include <string>

#include <sol/sol.hpp>

void BindLuaMath(sol::state& p_luaState);

namespace
{
	int g_checks = 0;
	int g_failures = 0;

	void Check(bool p_condition, const char* p_name)
	{
		++g_checks;
		std::printf("%s %s\n", p_condition ? "PASS" : "FAIL", p_name);
		if (!p_condition)
		{
			++g_failures;
		}
	}

	bool Approx(float a, float b, float p_epsilon = 1e-4f)
	{
		return std::abs(a - b) <= p_epsilon;
	}
}

int main()
{
	sol::state lua;
	// Same library set as the engine (LuaScriptEngine::CreateContext)
	lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table, sol::lib::coroutine);
	BindLuaMath(lua);

	const auto run = [&lua](const char* p_script) -> bool {
		auto result = lua.safe_script(p_script);
		if (!result.valid())
		{
			std::printf("  script error: %s\n", static_cast<sol::error>(result).what());
			return false;
		}
		return true;
	};

	// Direct-call constructors (new) and .new compatibility
	Check(run("local v = Vector3(1, 2, 3); _G.__ok = (v.x == 1 and v.y == 2 and v.z == 3)")
		&& lua["__ok"].get<bool>(), "Vector3(...) direct call");
	Check(run("local v = Vector3.new(4, 5, 6); _G.__ok = (v.x == 4 and v.y == 5 and v.z == 6)")
		&& lua["__ok"].get<bool>(), "Vector3.new(...) still works");
	// Missing components fall back to the C++ constructor defaults (0)
	Check(run("local v = Vector3(7); _G.__ok = (v.x == 7 and v.y == 0 and v.z == 0)")
		&& lua["__ok"].get<bool>(), "Vector3(7) partial arguments");
	Check(run("local v = Vector2(3); local w = Vector4(2); _G.__ok = (v.x == 3 and v.y == 0 and w.x == 2 and w.w == 0)")
		&& lua["__ok"].get<bool>(), "Vector2/Vector4 partial arguments");

	// Equality / inequality metamethods
	Check(run("_G.__ok = (Vector3(1,2,3) == Vector3(1,2,3)) and (Vector3(1,2,3) ~= Vector3(1,2,4))")
		&& lua["__ok"].get<bool>(), "Vector3 equality");
	Check(run("_G.__ok = (Vector2(1,2) == Vector2(1,2)) and (Vector4(1,2,3,4) == Vector4(1,2,3,4))")
		&& lua["__ok"].get<bool>(), "Vector2/Vector4 equality");
	Check(run("_G.__ok = (Quaternion(0,0,0,1) == Quaternion(0,0,0,1)) and (Quaternion(0,0,0,1) ~= Quaternion(1,0,0,0))")
		&& lua["__ok"].get<bool>(), "Quaternion equality");
	Check(run("_G.__ok = (Matrix4.Identity() == Matrix4.Identity())")
		&& lua["__ok"].get<bool>(), "Matrix4 equality");

	// Extra helpers
	Check(run("local v = Vector3(3,4,0); _G.__len2 = v:LengthSquared()")
		&& Approx(lua["__len2"].get<float>(), 25.0f), "Vector3 LengthSquared");
	Check(run("local v = Vector3(0,3,0); local n = v:Normalized(); _G.__ok = (math.abs(n.y - 1) < 1e-4 and v.y == 3)")
		&& lua["__ok"].get<bool>(), "Vector3 Normalized returns copy");
	Check(run("local v = Vector3(-1,2,-3):Abs(); _G.__ok = (v.x == 1 and v.y == 2 and v.z == 3)")
		&& lua["__ok"].get<bool>(), "Vector3 Abs");
	Check(run("local q = Quaternion.Identity(); _G.__ok = (q.x == 0 and q.y == 0 and q.z == 0 and math.abs(q.w - 1) < 1e-6)")
		&& lua["__ok"].get<bool>(), "Quaternion Identity");

	// Quaternion.LookAt: rotating the local forward axis (+Z in OvMaths)
	// must point along the requested forward direction.
	Check(run("local q = Quaternion.LookAt(Vector3(1,0,0), Vector3(0,1,0)); local f = q * Vector3(0,0,1); _G.__fx = f.x; _G.__fy = f.y; _G.__fz = f.z")
		&& Approx(lua["__fx"].get<float>(), 1.0f) && Approx(lua["__fy"].get<float>(), 0.0f) && Approx(lua["__fz"].get<float>(), 0.0f),
		"Quaternion LookAt (+X)");

	// Matrix tostring produces a readable dump instead of a placeholder
	Check(run("_G.__str = tostring(Matrix4.Identity())")
		&& lua["__str"].get<std::string>().find("(1.000000, 0.000000") != std::string::npos
		&& lua["__str"].get<std::string>().find("Can't show") == std::string::npos,
		"Matrix4 tostring");
	Check(run("_G.__str = tostring(Matrix3.Identity())")
		&& lua["__str"].get<std::string>().find("(1.000000, 0.000000, 0.000000)") != std::string::npos,
		"Matrix3 tostring");

	// Standard libraries the engine now exposes to scripts
	Check(run("_G.__ok = (string.format('%d-%s', 7, 'x') == '7-x') and (table.concat({1,2,3}, ',') == '1,2,3')")
		&& lua["__ok"].get<bool>(), "string/table libraries");
	Check(run("local co = coroutine.create(function() coroutine.yield(5) end); local ok, v = coroutine.resume(co); _G.__ok = ok and v == 5")
		&& lua["__ok"].get<bool>(), "coroutine library");

	std::printf("\n%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
