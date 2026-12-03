# Lua 5.5.1

This directory vendors Lua 5.5.1 from the official Lua GitHub repository,
tag `v5.5.1` (commit `7579fc9d7ed90240487251dfb69168f8e64e9294`):
https://github.com/lua/lua/releases/tag/v5.5.1

All Lua `.c` and `.h` library files are kept in `src/` and `include/` to
match this project's Premake layout. The standalone interpreter and amalgamated
build are not included. `include/llimits.h` only differs from upstream in trailing whitespace. Lua's MIT license is included at the end of `lua.h`.
See `Dependencies/sol/LUA55.md` for sol2 compatibility patches.
