/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <optional>
#include <unordered_map>

#include <OvTools/Eventing/Event.h>

#include <OvWindowing/Context/Device.h>
#include <OvWindowing/Cursor/ECursorShape.h>
#include <OvWindowing/Cursor/ECursorMode.h>
#include <OvWindowing/Settings/WindowSettings.h>

struct SDL_Window;
union SDL_Event;

namespace OvWindowing
{
	/**
	* A simple OS-based window.
	* It needs a Device (SDL3) to work. Windows are created with the
	* SDL_WINDOW_VULKAN flag and have no OpenGL context: presentation is
	* performed by the Vulkan rendering driver (see OvRendering).
	*/
	class Window
	{
	public:
		/* Inputs events */
		OvTools::Eventing::Event<int> KeyPressedEvent;
		OvTools::Eventing::Event<int> KeyReleasedEvent;
		OvTools::Eventing::Event<int> MouseButtonPressedEvent;
		OvTools::Eventing::Event<int> MouseButtonReleasedEvent;
		OvTools::Eventing::Event<double, double> MouseScrollEvent;

		/* Window events */
		OvTools::Eventing::Event<uint16_t, uint16_t> ResizeEvent;
		OvTools::Eventing::Event<uint16_t, uint16_t> FramebufferResizeEvent;
		OvTools::Eventing::Event<float, float> ContentScaleChangedEvent;
		OvTools::Eventing::Event<int16_t, int16_t> MoveEvent;
		OvTools::Eventing::Event<int16_t, int16_t> CursorMoveEvent;
		OvTools::Eventing::Event<> MinimizeEvent;
		OvTools::Eventing::Event<> MaximizeEvent;
		OvTools::Eventing::Event<> GainFocusEvent;
		OvTools::Eventing::Event<> LostFocusEvent;
		OvTools::Eventing::Event<> CloseEvent;

		/**
		* Create the window
		* @param p_device
		* @param p_windowSettings
		*/
		Window(Context::Device& p_device, const Settings::WindowSettings& p_windowSettings);

		/**
		* Destructor of the window, responsible of the SDL window memory free
		*/
		~Window();

		/**
		* Set Icon
		* @param p_filePath
		* @return True if the icon has been loaded and applied
		*/
		bool SetIcon(const std::string& p_filePath);

		/**
		* Set Icon from memory
		* @param p_data
		* @param p_width
		* @param p_height
		*/
		void SetIconFromMemory(uint8_t* p_data, uint32_t p_width, uint32_t p_height);

		/**
		* Find an instance of window with a given SDL_Window
		* @param p_sdlWindow
		*/
		static Window* FindInstance(SDL_Window* p_sdlWindow);

		/**
		* Resize the window
		* @param p_width
		* @param p_height
		*/
		void SetSize(uint16_t p_width, uint16_t p_height);

		/**
		* Defines a minimum size for the window
		* @param p_minimumWidth
		* @param p_minimumHeight
		* @note -1 (WindowSettings::DontCare) value means no limitation
		*/
		void SetMinimumSize(int16_t p_minimumWidth, int16_t p_minimumHeight);

		/**
		* Defines a maximum size for the window
		* @param p_maximumWidth
		* @note -1 (WindowSettings::DontCare) value means no limitation
		*/
		void SetMaximumSize(int16_t p_maximumWidth, int16_t p_maximumHeight);

		/**
		* Define a position for the window
		* @param p_x
		* @param p_y
		*/
		void SetPosition(int16_t p_x, int16_t p_y);

		/**
		* Minimize the window
		*/
		void Minimize() const;

		/**
		* Maximize the window
		*/
		void Maximize() const;

		/**
		* Restore the window
		*/
		void Restore() const;

		/**
		* Hides the specified window if it was previously visible
		*/
		void Hide() const;

		/**
		* Show the specified window if it was previously hidden
		*/
		void Show() const;

		/**
		* Focus the window
		*/
		void Focus() const;

		/**
		* Set the should close flag of the window to true
		* @param p_value
		*/
		void SetShouldClose(bool p_value) const;

		/**
		* Return true if the window should close
		*/
		bool ShouldClose() const;

		/**
		* Set the window in fullscreen or windowed mode
		* @param p_value (True for fullscreen mode, false for windowed)
		*/
		void SetFullscreen(bool p_value);

		/**
		* Switch the window to fullscreen or windowed mode depending
		* on the current state
		*/
		void ToggleFullscreen();

		/**
		* Return true if the window is fullscreen
		*/
		bool IsFullscreen() const;

		/**
		* Return true if the window is hidden
		*/
		bool IsHidden() const;

		/**
		* Return true if the windows is visible
		*/
		bool IsVisible() const;

		/**
		* Return true if the windows is maximized
		*/
		bool IsMaximized() const;

		/**
		* Return true if the windows is minimized
		*/
		bool IsMinimized() const;

		/**
		* Return true if the windows is focused
		*/
		bool IsFocused() const;

		/**
		* Return true if the windows is resizable
		*/
		bool IsResizable() const;

		/**
		* Return true if the windows is decorated
		*/
		bool IsDecorated() const;

		/**
		* @deprecated kept for API compatibility with the pre-Vulkan (GLFW)
		* codebase. Vulkan has no "current context" to make: the rendering
		* driver is bound to this window at construction time. This method
		* is now a no-op.
		*/
		void MakeCurrentContext() const;

		/**
		* Applies the deferred cursor shape.
		* @note With Vulkan, frames are presented by the rendering driver
		* (OvRendering::Context::Driver::OnFrameCompleted). This method now
		* only updates the cursor, so that OvWindowing has the final word.
		*/
		void SwapBuffers();

		/**
		* Define a mode for the mouse cursor
		* @param p_cursorMode
		*/
		void SetCursorMode(Cursor::ECursorMode p_cursorMode);

		/**
		* Define a shape to apply to the current cursor.
		* @param p_cursorShape
		* @note the cursor will only update on the next SwapBuffers call, this is so that OvWindowing has the final word.
		* @note when using ImGui, this needs to be called every frame to update the cursor shape
		*/
		void SetCursorShape(Cursor::ECursorShape p_cursorShape);

		/**
		* Move the cursor to the given position
		*/
		void SetCursorPosition(int16_t p_x, int16_t p_y);

		/**
		* Define a title for the window
		* @param p_title
		*/
		void SetTitle(const std::string& p_title);

		/**
		* Defines a refresh rate (Use WindowSettings::DontCare to use the highest available refresh rate)
		* @param p_refreshRate
		* @note You need to switch to fullscreen mode to apply this effect (Or leave fullscreen and re-apply)
		*/
		void SetRefreshRate(int32_t p_refreshRate);

		/**
		* Return the title of the window
		*/
		std::string GetTitle() const;

		/**
		* Return the current size of the window
		*/
		std::pair<uint16_t, uint16_t> GetSize() const;

		/**
		* Return the current minimum size of the window
		* @note -1 (WindowSettings::DontCare) values means no limitation
		*/
		std::pair<int16_t, int16_t> GetMinimumSize() const;

		/**
		* Return the current maximum size of the window
		* @note -1 (WindowSettings::DontCare) values means no limitation
		*/
		std::pair<int16_t, int16_t> GetMaximumSize() const;

		/**
		* Return the current position of the window
		*/
		std::pair<int16_t, int16_t> GetPosition() const;

		/**
		* Return the framebuffer size (Viewport size)
		*/
		std::pair<uint16_t, uint16_t> GetFramebufferSize() const;

		/**
		* Return the current cursor mode
		*/
		Cursor::ECursorMode GetCursorMode() const;

		/**
		* Return the current refresh rate (Only applied to the fullscreen mode).
		* If the value is -1 (WindowSettings::DontCare) the highest refresh rate will be used
		*/
		int32_t GetRefreshRate() const;

		/**
		* Returns the window content scale (ratio between current DPI and platform's default DPI)
		*/
		std::pair<float, float> GetContentScale() const;

		/**
		* Return SDL window
		*/
		SDL_Window* GetSdlWindow() const;

		/**
		* Return the device this window was created with
		*/
		Context::Device& GetDevice() const;

	private:
		friend class Context::Device;

		void CreateSdlWindow(const Settings::WindowSettings& p_windowSettings);

		/* SDL event dispatch (called by Device::PollEvents) */
		void HandleSdlEvent(const SDL_Event& p_event);

		/* Event listeners */
		void OnResize(uint16_t p_width, uint16_t p_height);
		void OnMove(int16_t p_x, int16_t p_y);

		/* Internal helpers */
		void UpdateSizeLimit() const;
		void ApplyFullscreenDisplayMode() const;

	private:
		/* This map is used to find a "Window" instance out of a "SDL_Window" instance */
		static std::unordered_map<SDL_Window*, Window*> __WINDOWS_MAP;

		Context::Device& m_device;
		SDL_Window* m_sdlWindow;

		/* Window settings */
		std::string m_title;
		std::pair<uint16_t, uint16_t> m_size;
		std::pair<int16_t, int16_t> m_minimumSize;
		std::pair<int16_t, int16_t> m_maximumSize;
		std::pair<int16_t, int16_t> m_position;
		bool m_fullscreen;
		int32_t m_refreshRate;
		Cursor::ECursorMode m_cursorMode;
		std::optional<Cursor::ECursorShape> m_cursorShape;
		mutable bool m_shouldClose = false;
	};
}
