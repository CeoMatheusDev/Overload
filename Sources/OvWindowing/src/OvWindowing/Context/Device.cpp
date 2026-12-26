/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvWindowing/Context/Device.h"

#include <stdexcept>

#include <SDL3/SDL.h>

#include "OvWindowing/Window.h"

OvTools::Eventing::Event<OvWindowing::Context::EDeviceError, std::string> OvWindowing::Context::Device::ErrorEvent;

namespace
{
	SDL_SystemCursor ToSdlCursor(OvWindowing::Cursor::ECursorShape p_shape)
	{
		switch (p_shape)
		{
		case OvWindowing::Cursor::ECursorShape::IBEAM:		return SDL_SYSTEM_CURSOR_TEXT;
		case OvWindowing::Cursor::ECursorShape::CROSSHAIR:	return SDL_SYSTEM_CURSOR_CROSSHAIR;
		case OvWindowing::Cursor::ECursorShape::HAND:		return SDL_SYSTEM_CURSOR_POINTER;
		case OvWindowing::Cursor::ECursorShape::HRESIZE:	return SDL_SYSTEM_CURSOR_EW_RESIZE;
		case OvWindowing::Cursor::ECursorShape::VRESIZE:	return SDL_SYSTEM_CURSOR_NS_RESIZE;
		case OvWindowing::Cursor::ECursorShape::ARROW:
		default:											return SDL_SYSTEM_CURSOR_DEFAULT;
		}
	}
}

OvWindowing::Context::Device::Device(const Settings::DeviceSettings& p_deviceSettings) :
	m_debugProfile(p_deviceSettings.debugProfile)
{
	if (SDL_Init(SDL_INIT_VIDEO) == false)
	{
		ErrorEvent.Invoke(EDeviceError::NOT_INITIALIZED, SDL_GetError());
		throw std::runtime_error("Failed to initialize SDL3");
	}

	CreateCursors();
	m_isAlive = true;
}

OvWindowing::Context::Device::~Device()
{
	if (m_isAlive)
	{
		DestroyCursors();
		SDL_Quit();
	}
}

std::pair<int16_t, int16_t> OvWindowing::Context::Device::GetMonitorSize() const
{
	const SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
	const SDL_DisplayMode* mode = displayID ? SDL_GetCurrentDisplayMode(displayID) : nullptr;

	if (!mode)
		return { 0, 0 };

	return std::pair<int16_t, int16_t>(static_cast<int16_t>(mode->w), static_cast<int16_t>(mode->h));
}

std::array<int, 4> OvWindowing::Context::Device::GetWorkAreaSize() const
{
	std::array<int, 4> workArea{ 0, 0, 0, 0 };

	const SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
	SDL_Rect usableBounds;
	if (displayID && SDL_GetDisplayUsableBounds(displayID, &usableBounds))
	{
		workArea = { usableBounds.x, usableBounds.y, usableBounds.w, usableBounds.h };
	}

	return workArea;
}

SDL_Cursor* OvWindowing::Context::Device::GetCursorInstance(Cursor::ECursorShape p_cursorShape) const
{
	const auto it = m_cursors.find(p_cursorShape);
	return it != m_cursors.end() ? it->second : nullptr;
}

bool OvWindowing::Context::Device::HasVsync() const
{
	return m_vsync;
}

void OvWindowing::Context::Device::SetVsync(bool p_value)
{
	// Vulkan has no swap interval: the flag is read by the rendering driver
	// when (re)creating the swapchain presentation mode.
	m_vsync = p_value;
}

void OvWindowing::Context::Device::PollEvents()
{
	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
		case SDL_EVENT_QUIT:
		{
			for (auto& [id, window] : m_windows)
			{
				if (window)
					window->SetShouldClose(true);
			}
			break;
		}
		default:
		{
			// Window events carry a windowID; input events carry one too.
			const SDL_WindowID windowID = event.window.windowID;
			if (auto it = m_windows.find(windowID); it != m_windows.end() && it->second)
			{
				it->second->HandleSdlEvent(event);
			}
			break;
		}
		}
	}
}

float OvWindowing::Context::Device::GetElapsedTime() const
{
	return static_cast<float>(SDL_GetTicksNS()) / 1000000000.0f;
}

void OvWindowing::Context::Device::RegisterWindow(Window& p_window)
{
	if (SDL_Window* sdlWindow = p_window.GetSdlWindow())
	{
		m_windows[SDL_GetWindowID(sdlWindow)] = &p_window;
	}
}

void OvWindowing::Context::Device::UnregisterWindow(Window& p_window)
{
	if (SDL_Window* sdlWindow = p_window.GetSdlWindow())
	{
		m_windows.erase(SDL_GetWindowID(sdlWindow));
	}
}

void OvWindowing::Context::Device::CreateCursors()
{
	m_cursors[Cursor::ECursorShape::ARROW]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::ARROW));
	m_cursors[Cursor::ECursorShape::IBEAM]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::IBEAM));
	m_cursors[Cursor::ECursorShape::CROSSHAIR] = SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::CROSSHAIR));
	m_cursors[Cursor::ECursorShape::HAND]		= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::HAND));
	m_cursors[Cursor::ECursorShape::HRESIZE]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::HRESIZE));
	m_cursors[Cursor::ECursorShape::VRESIZE]	= SDL_CreateSystemCursor(ToSdlCursor(Cursor::ECursorShape::VRESIZE));
}

void OvWindowing::Context::Device::DestroyCursors()
{
	for (auto& [shape, cursor] : m_cursors)
	{
		if (cursor)
			SDL_DestroyCursor(cursor);
	}
	m_cursors.clear();
}
