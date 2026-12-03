# Regression tests

On Linux, from the repository root:

- `Tests/Regression/run-utilities.sh` checks file-type round trips, size units, and POSIX shell argument quoting.
- `Tests/Regression/run-file-dialog.sh` uses a fake `zenity` to verify that special characters reach the dialog literally and are not executed.
- `Tests/Regression/run-lua.sh` compiles Lua 5.5.1, the actual math bindings and the script cache, then tests sol2 calls, callback dispatch (including dynamic methods), coroutines, GC and reload/error handling. Set `OVERLOAD_BENCHMARK=1` to compare callback dispatch against the previous implementation.
- `Tests/Regression/run-physics.sh` builds the bundled Bullet sources in a temporary directory and tests fixed stepping and physical object/engine lifetimes. It requires Python 3, make, and a C++20 compiler. Set `JOBS` to adjust parallel compilation.

- `Tests/Regression/run-project-management.sh` checks invalid project paths, folder creation, and project-file discovery; it requires a C++20 compiler with `<format>`.
- `Tests/Regression/run-ui-state.sh` verifies initial drag-and-drop state and bounded scene picking coordinates (requires a C++20 compiler).

These focused tests do not replace a full editor/game build or scene and Lua integration tests.
