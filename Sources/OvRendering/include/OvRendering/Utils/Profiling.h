/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <tracy/Tracy.hpp>

// GPU profiling zones (TracyOpenGL/TracyVulkan) were removed with the
// OpenGL backend. TracyGpuZone is kept as a CPU zone so existing call
// sites keep compiling without behavioural changes.
#ifndef TracyGpuZone
#define TracyGpuZone(name) ZoneScopedN(name)
#endif
