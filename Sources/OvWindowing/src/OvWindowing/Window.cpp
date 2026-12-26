/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvWindowing/Window.h"

#include <algorithm>
#include <stdexcept>

#include <SDL3/SDL.h>

#include <OvRendering/Data/Image.h>

#if defined(_WIN32)
#include <windows.h>
#endif

#include "OvWindowing/Inputs/KeyMapping.h"

std::unordered_map<SDL_Window*, OvWindowing::Window*> OvWindowing::Window::__WINDOWS_MAP;

OvWindowing::Window::Window(Context::Device& p_device, const Settings::WindowSettings& p_windowSettings) :
	m_device(p_device),
	m_title(p_windowSettings.title),
	m_size{ p_windowSettings.width, p_windowSettings.height },
	m_position{ p_windowSettings.x, p_windowSettings.y },
	m_minimumSize{ p_windowSettings.minimumWidth, p_windowSettings.minimumHeight },
	m_maximumSize{ p_windowSettings.maximumWidth, p_windowSettings.maximumHeight },
	m_fullscreen(p_windowSettings.fullscreen),
	m_refreshRate(p_windowSettings.refreshRate),
	m_cursorMode(p_windowSettings.cursorMode),
	m_cursorShape(p_windowSettings.cursorShape)
{
	CreateSdlWindow(p_windowSettings);

	SetCursorMode(p_windowSettings.cursorMode);
	SetCursorShape(p_windowSettings.cursorShape);

	ResizeEvent.AddListener(std::bind(&Window::OnResize, this, std::placeholders::_1, std::placeholders::_2));
	MoveEvent.AddListener(std::bind(&Window::OnMove, this, std::placeholders::_1, std::placeholders::_2));

	m_device.RegisterWindow(*this);
}

OvWindowing::Window::~Window()
{
	m_device.UnregisterWindow(*this);
	__WINDOWS_MAP.erase(m_sdlWindow);
	SDL_DestroyWindow(m_sdlWindow);
}

bool OvWindowing::Window::SetIcon(const std::string& p_filePath)
{
	if (OvRendering::Data::Image image{ p_filePath, false }; image && !image.isHDR)
	{
		SetIconFromMemory(
			static_cast<uint8_t*>(image.data),
			static_cast<uint32_t>(image.width),
			static_cast<uint32_t>(image.height)
		);
		return true;
	}

	return false;
}

void OvWindowing::Window::SetIconFromMemory(uint8_t* p_data, uint32_t p_width, uint32_t p_height)
{
	if (!p_data || p_width == 0u || p_height == 0u || !m_sdlWindow)
	{
		return;
	}

	SDL_Surface* icon = SDL_CreateSurface(static_cast<int>(p_width), static_cast<int>(p_height), SDL_PIXELFORMAT_RGBA8888);
	if (!icon)
		return;

	SDL_LockSurface(icon);
	std::copy_n(p_data, static_cast<size_t>(p_width) * p_height * 4u, static_cast<uint8_t*>(icon->pixels));
	SDL_UnlockSurface(icon);

	SDL_SetWindowIcon(m_sdlWindow, icon);
	SDL_DestroySurface(icon);
}

OvWindowing::Window* OvWindowing::Window::FindInstance(SDL_Window* p_sdlWindow)
{
	const auto it = __WINDOWS_MAP.find(p_sdlWindow);
	return it != __WINDOWS_MAP.end() ? it->second : nullptr;
}

void OvWindowing::Window::SetSize(uint16_t p_width, uint16_t p_height)
{
	if (m_sdlWindow)
		SDL_SetWindowSize(m_sdlWindow, static_cast<int>(p_width), static_cast<int>(p_height));
}

void OvWindowing::Window::SetMinimumSize(int16_t p_minimumWidth, int16_t p_minimumHeight)
{
	m_minimumSize.first = p_minimumWidth;
	m_minimumSize.second = p_minimumHeight;

	UpdateSizeLimit();
}

void OvWindowing::Window::SetMaximumSize(int16_t p_maximumWidth, int16_t p_maximumHeight)
{
	m_maximumSize.first = p_maximumWidth;
	m_maximumSize.second = p_maximumHeight;

	UpdateSizeLimit();
}

void OvWindowing::Window::SetPosition(int16_t p_x, int16_t p_y)
{
	m_position.first = p_x;
	m_position.second = p_y;

	if (m_sdlWindow)
		SDL_SetWindowPosition(m_sdlWindow, static_cast<int>(p_x), static_cast<int>(p_y));
}

void OvWindowing::Window::Minimize() const
{
	if (m_sdlWindow)
		SDL_MinimizeWindow(m_sdlWindow);
}

void OvWindowing::Window::Maximize() const
{
	if (m_sdlWindow)
		SDL_MaximizeWindow(m_sdlWindow);
}

void OvWindowing::Window::Restore() const
{
	if (m_sdlWindow)
		SDL_RestoreWindow(m_sdlWindow);
}

void OvWindowing::Window::Hide() const
{
	if (m_sdlWindow)
		SDL_HideWindow(m_sdlWindow);
}

void OvWindowing::Window::Show() const
{
	if (m_sdlWindow)
		SDL_ShowWindow(m_sdlWindow);
}

void OvWindowing::Window::Focus() const
{
	if (m_sdlWindow)
		SDL_RaiseWindow(m_sdlWindow);
}

void OvWindowing::Window::SetShouldClose(bool p_value) const
{
	m_shouldClose = p_value;
}

bool OvWindowing::Window::ShouldClose() const
{
	return m_shouldClose;
}

void OvWindowing::Window::SetFullscreen(bool p_value)
{
	m_fullscreen = p_value;

	if (!m_sdlWindow)
		return;

	if (p_value)
	{
		SDL_SetWindowSize(m_sdlWindow, static_cast<int>(m_size.first), static_cast<int>(m_size.second));
		ApplyFullscreenDisplayMode();
	}

	SDL_SetWindowFullscreen(m_sdlWindow, p_value);
}

void OvWindowing::Window::ToggleFullscreen()
{
	SetFullscreen(!m_fullscreen);
}

bool OvWindowing::Window::IsFullscreen() const
{
	return m_sdlWindow && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_FULLSCREEN);
}

bool OvWindowing::Window::IsHidden() const
{
	return !m_sdlWindow || (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_HIDDEN);
}

bool OvWindowing::Window::IsVisible() const
{
	return m_sdlWindow && !(SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_HIDDEN);
}

bool OvWindowing::Window::IsMaximized() const
{
	return m_sdlWindow && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_MAXIMIZED);
}

bool OvWindowing::Window::IsMinimized() const
{
	return m_sdlWindow && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_MINIMIZED);
}

bool OvWindowing::Window::IsFocused() const
{
	return m_sdlWindow && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_INPUT_FOCUS);
}

bool OvWindowing::Window::IsResizable() const
{
	return m_sdlWindow && (SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_RESIZABLE);
}

bool OvWindowing::Window::IsDecorated() const
{
	return m_sdlWindow && !(SDL_GetWindowFlags(m_sdlWindow) & SDL_WINDOW_BORDERLESS);
}

void OvWindowing::Window::MakeCurrentContext() const
{
	// No-op: Vulkan has no current context. The rendering driver is bound
	// to this window when it is created. Kept for API compatibility.
}

void OvWindowing::Window::SwapBuffers()
{
	if (m_cursorShape.has_value() && m_sdlWindow)
	{
		if (SDL_Cursor* cursor = m_device.GetCursorInstance(m_cursorShape.value()))
			SDL_SetCursor(cursor);
		m_cursorShape.reset();
	}

	// Presentation is performed by OvRendering::Context::Driver
	// (Driver::OnFrameCompleted submits and presents the swapchain image).
}

void OvWindowing::Window::SetCursorMode(Cursor::ECursorMode p_cursorMode)
{
	m_cursorMode = p_cursorMode;

	if (!m_sdlWindow)
		return;

	// Workaround to avoid mouse issues with RDP sessions on Windows.
#if defined(_WIN32)
	if (p_cursorMode == Cursor::ECursorMode::DISABLED && GetSystemMetrics(SM_REMOTESESSION))
	{
		return;
	}
#endif

	switch (p_cursorMode)
	{
	case Cursor::ECursorMode::DISABLED:
		SDL_SetWindowRelativeMouseMode(m_sdlWindow, true);
		SDL_ShowCursor();
		break;
	case Cursor::ECursorMode::HIDDEN:
		SDL_SetWindowRelativeMouseMode(m_sdlWindow, false);
		SDL_HideCursor();
		break;
	case Cursor::ECursorMode::NORMAL:
	default:
		SDL_SetWindowRelativeMouseMode(m_sdlWindow, false);
		SDL_ShowCursor();
		break;
	}
}

void OvWindowing::Window::SetCursorShape(Cursor::ECursorShape p_cursorShape)
{
	m_cursorShape = p_cursorShape;
}

void OvWindowing::Window::SetCursorPosition(int16_t p_x, int16_t p_y)
{
	if (m_sdlWindow)
		SDL_WarpMouseInWindow(m_sdlWindow, static_cast<float>(p_x), static_cast<float>(p_y));
}

void OvWindowing::Window::SetTitle(const std::string& p_title)
{
	m_title = p_title;
	if (m_sdlWindow)
		SDL_SetWindowTitle(m_sdlWindow, p_title.c_str());
}

void OvWindowing::Window::SetRefreshRate(int32_t p_refreshRate)
{
	m_refreshRate = p_refreshRate;
}

std::string OvWindowing::Window::GetTitle() const
{
	return m_title;
}

std::pair<uint16_t, uint16_t> OvWindowing::Window::GetSize() const
{
	int width = 0, height = 0;
	if (m_sdlWindow)
		SDL_GetWindowSize(m_sdlWindow, &width, &height);
	return std::make_pair(static_cast<uint16_t>(std::max(width, 0)), static_cast<uint16_t>(std::max(height, 0)));
}

std::pair<int16_t, int16_t> OvWindowing::Window::GetMinimumSize() const
{
	return m_minimumSize;
}

std::pair<int16_t, int16_t> OvWindowing::Window::GetMaximumSize() const
{
	return m_maximumSize;
}

std::pair<int16_t, int16_t> OvWindowing::Window::GetPosition() const
{
	int x = 0, y = 0;
	if (m_sdlWindow)
		SDL_GetWindowPosition(m_sdlWindow, &x, &y);
	return std::make_pair(static_cast<int16_t>(x), static_cast<int16_t>(y));
}

std::pair<uint16_t, uint16_t> OvWindowing::Window::GetFramebufferSize() const
{
	int width = 0, height = 0;
	if (m_sdlWindow)
		SDL_GetWindowSizeInPixels(m_sdlWindow, &width, &height);
	return std::make_pair(static_cast<uint16_t>(std::max(width, 0)), static_cast<uint16_t>(std::max(height, 0)));
}

OvWindowing::Cursor::ECursorMode OvWindowing::Window::GetCursorMode() const
{
	return m_cursorMode;
}

int32_t OvWindowing::Window::GetRefreshRate() const
{
	return m_refreshRate;
}

std::pair<float, float> OvWindowing::Window::GetContentScale() const
{
	float scale = m_sdlWindow ? SDL_GetWindowDisplayScale(m_sdlWindow) : 0.0f;
	if (scale <= 0.0f)
		scale = 1.0f;
	return { scale, scale };
}

SDL_Window* OvWindowing::Window::GetSdlWindow() const
{
	return m_sdlWindow;
}

OvWindowing::Context::Device& OvWindowing::Window::GetDevice() const
{
	return m_device;
}

void OvWindowing::Window::CreateSdlWindow(const Settings::WindowSettings& p_windowSettings)
{
	SDL_WindowFlags flags = SDL_WINDOW_VULKAN;
	if (p_windowSettings.resizable)				flags |= SDL_WINDOW_RESIZABLE;
	if (!p_windowSettings.decorated)				flags |= SDL_WINDOW_BORDERLESS;
	if (p_windowSettings.floating)				flags |= SDL_WINDOW_ALWAYS_ON_TOP;
	if (!p_windowSettings.visible)				flags |= SDL_WINDOW_HIDDEN;
	if (p_windowSettings.maximized)				flags |= SDL_WINDOW_MAXIMIZED;
	if (m_fullscreen)							flags |= SDL_WINDOW_FULLSCREEN;
	if (p_windowSettings.focused)				flags |= SDL_WINDOW_INPUT_FOCUS;

	// SDL3's SDL_CreateWindow no longer takes a position: it is applied
	// after creation with SDL_SetWindowPosition below.
	m_sdlWindow = SDL_CreateWindow(
		m_title.c_str(),
		static_cast<int>(m_size.first),
		static_cast<int>(m_size.second),
		flags
	);

	if (m_sdlWindow)
	{
		const int x = (m_position.first == Settings::WindowSettings::DontCare) ?
			SDL_WINDOWPOS_CENTERED : static_cast<int>(m_position.first);
		const int y = (m_position.second == Settings::WindowSettings::DontCare) ?
			SDL_WINDOWPOS_CENTERED : static_cast<int>(m_position.second);
		SDL_SetWindowPosition(m_sdlWindow, x, y);
	}

	if (!m_sdlWindow)
	{
		Context::Device::ErrorEvent.Invoke(Context::EDeviceError::PLATFORM_ERROR, SDL_GetError());
		throw std::runtime_error("Failed to create SDL window");
	}

	if (m_fullscreen)
		ApplyFullscreenDisplayMode();

	UpdateSizeLimit();
	__WINDOWS_MAP[m_sdlWindow] = this;
}

void OvWindowing::Window::HandleSdlEvent(const SDL_Event& p_event)
{
	using namespace Inputs::Detail;

	switch (p_event.type)
	{
	case SDL_EVENT_KEY_DOWN:
		if (!p_event.key.repeat)
			KeyPressedEvent.Invoke(static_cast<int>(ToEKey(p_event.key.scancode)));
		break;

	case SDL_EVENT_KEY_UP:
		KeyReleasedEvent.Invoke(static_cast<int>(ToEKey(p_event.key.scancode)));
		break;

	case SDL_EVENT_MOUSE_BUTTON_DOWN:
		MouseButtonPressedEvent.Invoke(static_cast<int>(ToEMouseButton(p_event.button.button)));
		break;

	case SDL_EVENT_MOUSE_BUTTON_UP:
		MouseButtonReleasedEvent.Invoke(static_cast<int>(ToEMouseButton(p_event.button.button)));
		break;

	case SDL_EVENT_MOUSE_WHEEL:
	{
		double x = p_event.wheel.x;
		double y = p_event.wheel.y;
		if (p_event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
		{
			x = -x;
			y = -y;
		}
		MouseScrollEvent.Invoke(x, y);
		break;
	}

	case SDL_EVENT_MOUSE_MOTION:
		CursorMoveEvent.Invoke(
			static_cast<int16_t>(p_event.motion.x),
			static_cast<int16_t>(p_event.motion.y)
		);
		break;

	case SDL_EVENT_WINDOW_RESIZED:
		ResizeEvent.Invoke(
			static_cast<uint16_t>(std::max(p_event.window.data1, 0)),
			static_cast<uint16_t>(std::max(p_event.window.data2, 0))
		);
		break;

	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		FramebufferResizeEvent.Invoke(
			static_cast<uint16_t>(std::max(p_event.window.data1, 0)),
			static_cast<uint16_t>(std::max(p_event.window.data2, 0))
		);
		break;

	case SDL_EVENT_WINDOW_MOVED:
		MoveEvent.Invoke(
			static_cast<int16_t>(p_event.window.data1),
			static_cast<int16_t>(p_event.window.data2)
		);
		break;

	case SDL_EVENT_WINDOW_MINIMIZED:
		MinimizeEvent.Invoke();
		break;

	case SDL_EVENT_WINDOW_MAXIMIZED:
	case SDL_EVENT_WINDOW_RESTORED:
		MaximizeEvent.Invoke();
		break;

	case SDL_EVENT_WINDOW_FOCUS_GAINED:
		GainFocusEvent.Invoke();
		break;

	case SDL_EVENT_WINDOW_FOCUS_LOST:
		LostFocusEvent.Invoke();
		break;

	case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
	{
		const auto [scaleX, scaleY] = GetContentScale();
		ContentScaleChangedEvent.Invoke(scaleX, scaleY);
		break;
	}

	case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
		m_shouldClose = true;
		CloseEvent.Invoke();
		break;

	default:
		break;
	}
}

void OvWindowing::Window::OnResize(uint16_t p_width, uint16_t p_height)
{
	m_size.first = p_width;
	m_size.second = p_height;
}

void OvWindowing::Window::OnMove(int16_t p_x, int16_t p_y)
{
	if (!m_fullscreen)
	{
		m_position.first = p_x;
		m_position.second = p_y;
	}
}

void OvWindowing::Window::UpdateSizeLimit() const
{
	if (!m_sdlWindow)
		return;

	SDL_SetWindowMinimumSize(
		m_sdlWindow,
		std::max(static_cast<int>(m_minimumSize.first), 0),
		std::max(static_cast<int>(m_minimumSize.second), 0)
	);
	SDL_SetWindowMaximumSize(
		m_sdlWindow,
		std::max(static_cast<int>(m_maximumSize.first), 0),
		std::max(static_cast<int>(m_maximumSize.second), 0)
	);
}

void OvWindowing::Window::ApplyFullscreenDisplayMode() const
{
	if (!m_sdlWindow || m_refreshRate == Settings::WindowSettings::DontCare)
		return;

	const SDL_DisplayID displayID = SDL_GetDisplayForWindow(m_sdlWindow);
	if (!displayID)
		return;

	int count = 0;
	SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(displayID, &count);
	if (!modes)
		return;

	SDL_DisplayMode* bestMode = nullptr;
	for (int i = 0; i < count; ++i)
	{
		if (!modes[i])
			continue;
		if (modes[i]->refresh_rate == static_cast<float>(m_refreshRate) &&
			(m_size.first == 0 || modes[i]->w == static_cast<int>(m_size.first)) &&
			(m_size.second == 0 || modes[i]->h == static_cast<int>(m_size.second)))
		{
			bestMode = modes[i];
			break;
		}
	}

	if (bestMode)
		SDL_SetWindowFullscreenMode(m_sdlWindow, bestMode);

	SDL_free(modes);
}
