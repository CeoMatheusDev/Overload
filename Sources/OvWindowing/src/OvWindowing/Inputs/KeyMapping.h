/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <SDL3/SDL_scancode.h>

#include "OvWindowing/Inputs/EKey.h"
#include "OvWindowing/Inputs/EMouseButton.h"

namespace OvWindowing::Inputs::Detail
{
	/**
	* EKey values are kept identical to the pre-SDL3 (GLFW) ones for
	* compatibility with existing scripts and settings. These helpers
	* translate between EKey and SDL scancodes.
	*/
	inline EKey ToEKey(SDL_Scancode p_scancode)
	{
		// Letters and digits are contiguous in both enumerations.
		if (p_scancode >= SDL_SCANCODE_A && p_scancode <= SDL_SCANCODE_Z)
			return static_cast<EKey>(static_cast<int>(EKey::KEY_A) + (p_scancode - SDL_SCANCODE_A));
		if (p_scancode >= SDL_SCANCODE_1 && p_scancode <= SDL_SCANCODE_0)
			return static_cast<EKey>(static_cast<int>(EKey::KEY_1) + (p_scancode - SDL_SCANCODE_1));
		if (p_scancode >= SDL_SCANCODE_F1 && p_scancode <= SDL_SCANCODE_F12)
			return static_cast<EKey>(static_cast<int>(EKey::KEY_F1) + (p_scancode - SDL_SCANCODE_F1));
		if (p_scancode >= SDL_SCANCODE_KP_0 && p_scancode <= SDL_SCANCODE_KP_9)
			return static_cast<EKey>(static_cast<int>(EKey::KEY_KP_0) + (p_scancode - SDL_SCANCODE_KP_0));

		switch (p_scancode)
		{
		case SDL_SCANCODE_SPACE:			return EKey::KEY_SPACE;
		case SDL_SCANCODE_APOSTROPHE:		return EKey::KEY_APOSTROPHE;
		case SDL_SCANCODE_COMMA:			return EKey::KEY_COMMA;
		case SDL_SCANCODE_MINUS:			return EKey::KEY_MINUS;
		case SDL_SCANCODE_PERIOD:			return EKey::KEY_PERIOD;
		case SDL_SCANCODE_SLASH:			return EKey::KEY_SLASH;
		case SDL_SCANCODE_SEMICOLON:		return EKey::KEY_SEMICOLON;
		case SDL_SCANCODE_EQUALS:			return EKey::KEY_EQUAL;
		case SDL_SCANCODE_LEFTBRACKET:		return EKey::KEY_LEFT_BRACKET;
		case SDL_SCANCODE_BACKSLASH:		return EKey::KEY_BACKSLASH;
		case SDL_SCANCODE_RIGHTBRACKET:		return EKey::KEY_RIGHT_BRACKET;
		case SDL_SCANCODE_GRAVE:			return EKey::KEY_GRAVE_ACCENT;
		case SDL_SCANCODE_ESCAPE:			return EKey::KEY_ESCAPE;
		case SDL_SCANCODE_RETURN:			return EKey::KEY_ENTER;
		case SDL_SCANCODE_TAB:				return EKey::KEY_TAB;
		case SDL_SCANCODE_BACKSPACE:		return EKey::KEY_BACKSPACE;
		case SDL_SCANCODE_INSERT:			return EKey::KEY_INSERT;
		case SDL_SCANCODE_DELETE:			return EKey::KEY_DELETE;
		case SDL_SCANCODE_RIGHT:			return EKey::KEY_RIGHT;
		case SDL_SCANCODE_LEFT:				return EKey::KEY_LEFT;
		case SDL_SCANCODE_DOWN:				return EKey::KEY_DOWN;
		case SDL_SCANCODE_UP:				return EKey::KEY_UP;
		case SDL_SCANCODE_PAGEUP:			return EKey::KEY_PAGE_UP;
		case SDL_SCANCODE_PAGEDOWN:			return EKey::KEY_PAGE_DOWN;
		case SDL_SCANCODE_HOME:				return EKey::KEY_HOME;
		case SDL_SCANCODE_END:				return EKey::KEY_END;
		case SDL_SCANCODE_CAPSLOCK:			return EKey::KEY_CAPS_LOCK;
		case SDL_SCANCODE_SCROLLLOCK:		return EKey::KEY_SCROLL_LOCK;
		case SDL_SCANCODE_NUMLOCKCLEAR:		return EKey::KEY_NUM_LOCK;
		case SDL_SCANCODE_PRINTSCREEN:		return EKey::KEY_PRINT_SCREEN;
		case SDL_SCANCODE_PAUSE:			return EKey::KEY_PAUSE;
		case SDL_SCANCODE_KP_PERIOD:		return EKey::KEY_KP_DECIMAL;
		case SDL_SCANCODE_KP_DIVIDE:		return EKey::KEY_KP_DIVIDE;
		case SDL_SCANCODE_KP_MULTIPLY:		return EKey::KEY_KP_MULTIPLY;
		case SDL_SCANCODE_KP_MINUS:			return EKey::KEY_KP_SUBTRACT;
		case SDL_SCANCODE_KP_PLUS:			return EKey::KEY_KP_ADD;
		case SDL_SCANCODE_KP_ENTER:			return EKey::KEY_KP_ENTER;
		case SDL_SCANCODE_KP_EQUALS:		return EKey::KEY_KP_EQUAL;
		case SDL_SCANCODE_LSHIFT:			return EKey::KEY_LEFT_SHIFT;
		case SDL_SCANCODE_LCTRL:			return EKey::KEY_LEFT_CONTROL;
		case SDL_SCANCODE_LALT:				return EKey::KEY_LEFT_ALT;
		case SDL_SCANCODE_LGUI:				return EKey::KEY_LEFT_SUPER;
		case SDL_SCANCODE_RSHIFT:			return EKey::KEY_RIGHT_SHIFT;
		case SDL_SCANCODE_RCTRL:			return EKey::KEY_RIGHT_CONTROL;
		case SDL_SCANCODE_RALT:				return EKey::KEY_RIGHT_ALT;
		case SDL_SCANCODE_RGUI:				return EKey::KEY_RIGHT_SUPER;
		case SDL_SCANCODE_APPLICATION:		return EKey::KEY_MENU;
		default:							return EKey::KEY_UNKNOWN;
		}
	}

	inline SDL_Scancode ToSDLScancode(EKey p_key)
	{
		const int key = static_cast<int>(p_key);

		if (key >= static_cast<int>(EKey::KEY_A) && key <= static_cast<int>(EKey::KEY_Z))
			return static_cast<SDL_Scancode>(SDL_SCANCODE_A + (key - static_cast<int>(EKey::KEY_A)));
		if (key >= static_cast<int>(EKey::KEY_1) && key <= static_cast<int>(EKey::KEY_0))
			return static_cast<SDL_Scancode>(SDL_SCANCODE_1 + (key - static_cast<int>(EKey::KEY_1)));
		if (key >= static_cast<int>(EKey::KEY_F1) && key <= static_cast<int>(EKey::KEY_F12))
			return static_cast<SDL_Scancode>(SDL_SCANCODE_F1 + (key - static_cast<int>(EKey::KEY_F1)));
		if (key >= static_cast<int>(EKey::KEY_KP_0) && key <= static_cast<int>(EKey::KEY_KP_9))
			return static_cast<SDL_Scancode>(SDL_SCANCODE_KP_0 + (key - static_cast<int>(EKey::KEY_KP_0)));

		switch (p_key)
		{
		case EKey::KEY_SPACE:			return SDL_SCANCODE_SPACE;
		case EKey::KEY_APOSTROPHE:		return SDL_SCANCODE_APOSTROPHE;
		case EKey::KEY_COMMA:			return SDL_SCANCODE_COMMA;
		case EKey::KEY_MINUS:			return SDL_SCANCODE_MINUS;
		case EKey::KEY_PERIOD:			return SDL_SCANCODE_PERIOD;
		case EKey::KEY_SLASH:			return SDL_SCANCODE_SLASH;
		case EKey::KEY_SEMICOLON:		return SDL_SCANCODE_SEMICOLON;
		case EKey::KEY_EQUAL:			return SDL_SCANCODE_EQUALS;
		case EKey::KEY_LEFT_BRACKET:	return SDL_SCANCODE_LEFTBRACKET;
		case EKey::KEY_BACKSLASH:		return SDL_SCANCODE_BACKSLASH;
		case EKey::KEY_RIGHT_BRACKET:	return SDL_SCANCODE_RIGHTBRACKET;
		case EKey::KEY_GRAVE_ACCENT:	return SDL_SCANCODE_GRAVE;
		case EKey::KEY_ESCAPE:			return SDL_SCANCODE_ESCAPE;
		case EKey::KEY_ENTER:			return SDL_SCANCODE_RETURN;
		case EKey::KEY_TAB:				return SDL_SCANCODE_TAB;
		case EKey::KEY_BACKSPACE:		return SDL_SCANCODE_BACKSPACE;
		case EKey::KEY_INSERT:			return SDL_SCANCODE_INSERT;
		case EKey::KEY_DELETE:			return SDL_SCANCODE_DELETE;
		case EKey::KEY_RIGHT:			return SDL_SCANCODE_RIGHT;
		case EKey::KEY_LEFT:			return SDL_SCANCODE_LEFT;
		case EKey::KEY_DOWN:			return SDL_SCANCODE_DOWN;
		case EKey::KEY_UP:				return SDL_SCANCODE_UP;
		case EKey::KEY_PAGE_UP:			return SDL_SCANCODE_PAGEUP;
		case EKey::KEY_PAGE_DOWN:		return SDL_SCANCODE_PAGEDOWN;
		case EKey::KEY_HOME:			return SDL_SCANCODE_HOME;
		case EKey::KEY_END:				return SDL_SCANCODE_END;
		case EKey::KEY_CAPS_LOCK:		return SDL_SCANCODE_CAPSLOCK;
		case EKey::KEY_SCROLL_LOCK:		return SDL_SCANCODE_SCROLLLOCK;
		case EKey::KEY_NUM_LOCK:		return SDL_SCANCODE_NUMLOCKCLEAR;
		case EKey::KEY_PRINT_SCREEN:	return SDL_SCANCODE_PRINTSCREEN;
		case EKey::KEY_PAUSE:			return SDL_SCANCODE_PAUSE;
		case EKey::KEY_KP_DECIMAL:		return SDL_SCANCODE_KP_PERIOD;
		case EKey::KEY_KP_DIVIDE:		return SDL_SCANCODE_KP_DIVIDE;
		case EKey::KEY_KP_MULTIPLY:		return SDL_SCANCODE_KP_MULTIPLY;
		case EKey::KEY_KP_SUBTRACT:		return SDL_SCANCODE_KP_MINUS;
		case EKey::KEY_KP_ADD:			return SDL_SCANCODE_KP_PLUS;
		case EKey::KEY_KP_ENTER:		return SDL_SCANCODE_KP_ENTER;
		case EKey::KEY_KP_EQUAL:		return SDL_SCANCODE_KP_EQUALS;
		case EKey::KEY_LEFT_SHIFT:		return SDL_SCANCODE_LSHIFT;
		case EKey::KEY_LEFT_CONTROL:	return SDL_SCANCODE_LCTRL;
		case EKey::KEY_LEFT_ALT:		return SDL_SCANCODE_LALT;
		case EKey::KEY_LEFT_SUPER:		return SDL_SCANCODE_LGUI;
		case EKey::KEY_RIGHT_SHIFT:		return SDL_SCANCODE_RSHIFT;
		case EKey::KEY_RIGHT_CONTROL:	return SDL_SCANCODE_RCTRL;
		case EKey::KEY_RIGHT_ALT:		return SDL_SCANCODE_RALT;
		case EKey::KEY_RIGHT_SUPER:		return SDL_SCANCODE_RGUI;
		case EKey::KEY_MENU:			return SDL_SCANCODE_APPLICATION;
		default:						return SDL_SCANCODE_UNKNOWN;
		}
	}

	/**
	* EMouseButton values are GLFW-style (LEFT=0, RIGHT=1, MIDDLE=2, extra
	* buttons follow), SDL button ids are 1-based (LEFT=1, MIDDLE=2, RIGHT=3).
	*/
	inline uint8_t ToSdlButton(EMouseButton p_button)
	{
		switch (p_button)
		{
		case EMouseButton::MOUSE_BUTTON_LEFT:	return 1; // SDL_BUTTON_LEFT
		case EMouseButton::MOUSE_BUTTON_MIDDLE: return 2; // SDL_BUTTON_MIDDLE
		case EMouseButton::MOUSE_BUTTON_RIGHT:	return 3; // SDL_BUTTON_RIGHT
		default:								return static_cast<uint8_t>(p_button) + 1;
		}
	}

	inline EMouseButton ToEMouseButton(uint8_t p_sdlButton)
	{
		switch (p_sdlButton)
		{
		case 1:	return EMouseButton::MOUSE_BUTTON_LEFT;
		case 2:	return EMouseButton::MOUSE_BUTTON_MIDDLE;
		case 3:	return EMouseButton::MOUSE_BUTTON_RIGHT;
		default:return static_cast<EMouseButton>(p_sdlButton - 1);
		}
	}
}
