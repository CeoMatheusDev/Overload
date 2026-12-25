/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

namespace OvEditor::Core
{
	class Context;
	class EditorActions;
	class PanelsManager;
	class EditorEventBus;
	class CommandStack;
	class LayoutManager;
	class EditorToolRegistry;

	/**
	* Services offered to editor tools.
	*
	* The host is a plain aggregate of references: a tool receives exactly the editor services
	* it can legitimately use, instead of a pointer to the whole editor.
	*/
	struct EditorToolHost
	{
		Context& context;
		EditorActions& actions;
		PanelsManager& panels;
		EditorEventBus& events;
		CommandStack& commands;
		LayoutManager& layouts;
		EditorToolRegistry& tools;
	};
}
