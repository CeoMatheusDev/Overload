/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <lua.h>

// Tracy's Lua integration targets the stock Lua 5.1-5.4 C API and cannot be
// compiled against Luau (lua_pushcfunction takes a debug name, and several
// standard library entry points are absent). Profiling remains available for
// native code; the scripting bridge is intentionally a no-op.
void BindLuaProfiler(lua_State*)
{
}
