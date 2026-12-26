/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <unordered_map>
#include <array>

#include <OvTools/Eventing/Event.h>

#include "OvWindowing/Context/EDeviceError.h"
#include "OvWindowing/Settings/DeviceSettings.h"
#include "OvWindowing/Cursor/ECursorShape.h"

struct SDL_Window;
struct SDL_Cursor;
typedef uint32_t SDL_WindowID;

namespace OvWindowing
{
	class Window;
}

namespace OvWindowing::Context
{
	/**
	* The Device represents the windowing context. It is necessary to create a device
	* to create a window.
	* @note Backed by SDL3: initializing the device calls SDL_Init(SDL_INIT_VIDEO)
	* and PollEvents() pumps the SDL event queue, dispatching events to windows.
	*/
	class Device
	{
	public:
		/**
		* Bind a listener to this event to receive device errors
		*/
		static OvTools::Eventing::Event<EDeviceError, std::string> ErrorEvent;

		/**
		* The constructor of the device will take care about SDL initialization
		*/
		Device(const Settings::DeviceSettings& p_deviceSettings);

		/**
		* The destructor of the device will take care about SDL destruction
		*/
		~Device();

		/**
		* Return the size, in pixels, of the primary monitor
		*/
		std::pair<int16_t, int16_t> GetMonitorSize() const;

		/**
		* Return the size, in pixels, of the work area of the primary monitor
		*/
		std::array<int, 4> GetWorkAreaSize() const;

		/**
		* Return an instance of SDL_Cursor corresponding to the given shape
		* @param p_cursorShape
		*/
		SDL_Cursor* GetCursorInstance(Cursor::ECursorShape p_cursorShape) const;

		/**
		* Return true if the vsync is currently enabled
		* @note With Vulkan there is no per-context swap interval: the flag is
		* stored here and consumed by the rendering driver, which selects the
		* swapchain present mode (VK_PRESENT_MODE_FIFO_KHR when enabled,
		* VK_PRESENT_MODE_IMMEDIATE_KHR otherwise).
		*/
		bool HasVsync() const;

		/**
		* Enable or disable the vsync
		* @param p_value (True to enable vsync)
		*/
		void SetVsync(bool p_value);

		/**
		* Pump the SDL event queue and dispatch events to created windows
		* @note Should be called every frame
		*/
		void PollEvents();

		/**
		* Returns the elapsed time since the device startup
		*/
		float GetElapsedTime() const;

		/**
		* Register a window so PollEvents() can dispatch SDL events to it
		* @note Called by the Window constructor. Not meant for application code.
		*/
		void RegisterWindow(Window& p_window);

		/**
		* Unregister a window
		* @note Called by the Window destructor. Not meant for application code.
		*/
		void UnregisterWindow(Window& p_window);

	private:
		void CreateCursors();
		void DestroyCursors();

	private:
		bool m_vsync = true;
		bool m_isAlive = false;
		bool m_debugProfile = false;
		std::unordered_map<Cursor::ECursorShape, SDL_Cursor*> m_cursors;
		std::unordered_map<SDL_WindowID, Window*> m_windows;
	};
}
