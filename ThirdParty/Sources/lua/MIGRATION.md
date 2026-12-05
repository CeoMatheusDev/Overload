# Migrating projects to Lua 5.5

Overload now embeds Lua 5.5.1; the runtime still exposes the same selected
standard libraries (base and math) and the engine's existing bindings. Review
and test existing scripts for Lua language/runtime changes before shipping.
Lua binary chunks compiled with Lua 5.4 cannot be loaded by 5.5: distribute
source scripts or regenerate bytecode with Lua 5.5. Native Lua C modules must
also be rebuilt for the new Lua ABI.

New `.luarc.json` files use the version of Lua embedded in the engine. Existing
project files are deliberately not overwritten; use the editor's Lua symbols
regeneration action if you want to regenerate one, after saving any custom
settings. See `Dependencies/sol/LUA55.md` for the temporary sol2 patches.

Compiled chunks are cached per Lua state based on path, modification time and
file size. Each behaviour executes its chunk separately and receives its own
returned table; **Refresh Scripts** recreates the state and clears the cache.
