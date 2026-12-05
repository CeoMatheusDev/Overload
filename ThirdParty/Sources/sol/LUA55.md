# sol2 Lua 5.5 compatibility

The vendored sol2 is 3.5.0. Official Lua 5.5 support has not yet been
released upstream. The compatibility guards and custom-allocator constructor
are adapted from https://github.com/ThePhD/sol2/pull/1723. Unlike that PR,
the constructor uses `luaL_makeseed` for the new seed parameter and
`state_view.hpp` maps the GC mode parameters to Lua 5.5's `LUA_GCPARAM` API.
Lua 5.5 has different generational thresholds, so the old `major_multiplier`
is mapped to the minor-to-major threshold.

Header discovery also prefers `<lua.h>` from the configured include path over
a potentially unrelated system `<lua/lua.h>`.

These patches are local and should be revisited when a stable sol2 release
with Lua 5.5 support is available. `Tests/Regression/run-lua.sh` checks the
vendored library, sol2 bindings, allocator, errors, coroutines and GC modes.
