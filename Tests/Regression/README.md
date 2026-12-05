# Regression tests

On Linux, from the repository root:

- `Tests/Regression/run-drawable-benchmark.sh` compares copying and moving actual descriptor-bearing drawables using a synthetic CPU workload; it does not measure GPU work or game FPS.
- `Tests/Regression/run-frustum-c.sh` compiles the frustum kernels as strict C17 and compares cube classification to the prior algorithm, including boundaries, non-finite values and randomized planes. The scene integration test checks the C++ wrapper.
- `Tests/Regression/run-frustum-benchmark.sh` checks the C++ wrapper against the old C++ implementation near boundaries, then compares their performance on mixed inputs. Results vary with compiler and hardware and are not whole-engine frame-rate measurements. The engine currently has no internal callers of the cube test; its normal mesh culling uses bounding spheres.
- `Tests/Regression/run-component-benchmark.sh` compares the old and new lookup loops on an isolated eight-component fixture; results depend on compiler, hardware, and workload and do not represent whole-engine performance.
- `Tests/Regression/run-event.sh` checks event dispatch, listener mutation, nesting, exceptions and copying. Events are single-threaded; callbacks run in registration order, and listeners added during dispatch are deferred until the next invocation (including nested invocations).
- `Tests/Regression/run-utilities.sh` checks file-type round trips, size units, and POSIX shell argument quoting.
- `Tests/Regression/run-file-dialog.sh` uses a fake `zenity` to verify that special characters reach the dialog literally and are not executed.
- `Tests/Regression/run-lua.sh` compiles Luau, the actual math bindings, the binding layer and the script cache, then tests constructors, fields, operators, callback dispatch (including dynamic methods and nested calls), coroutines, GC and reload/error handling. It also checks that every shipped Lua API-definition script still parses.
- `Tests/Regression/run-audio.sh` decodes generated WAV and a small generated FLAC tone and checks real SoLoud mixing and source state with the explicit offline backend; it requires a C++20 compiler with `<format>`.
- `Tests/Regression/run-physics.sh` builds the bundled Bullet sources in a temporary directory and tests fixed stepping and physical object/engine lifetimes. It requires find, xargs, and a C++20 compiler. Set `JOBS` to adjust parallel compilation.

- `Tests/Regression/run-project-management.sh` checks invalid project paths, folder creation, and project-file discovery; it requires a C++20 compiler with `<format>`.
- `Tests/Regression/run-ui-state.sh` verifies initial drag-and-drop state and bounded scene picking coordinates (requires a C++20 compiler).

These focused tests do not replace a full editor/game build or scene and Lua integration tests.

The Debug Meson option `-Dintegration_tests=true` enables the `scene-lua-physics` test. It runs an actual scene, Lua behaviour lifecycle, module loading, and Bullet collision callbacks; use `meson test -C <build-directory> --print-errorlogs`.

The Debug option `-Dgraphics_tests=true` enables the `graphics-render` test, which requires a display with OpenGL 4.5. It compiles a shader, renders a triangle, checks the resulting pixel, and repeatedly reloads a real OBJ while checking that replaced GPU mesh objects are deleted and failed reloads preserve the model; it also executes the shadow pass with multiple lights and verifies that only the first eligible directional light is rendered (the shader still supports one shadow map).

Set `OVERLOAD_AUDIO_DEVICE=1` for `run-audio.sh` to additionally test playback through the default audio device. Without it, the test explicitly uses the offline mixer and does not test audible output.
