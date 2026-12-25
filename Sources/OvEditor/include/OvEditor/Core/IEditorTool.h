/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>

namespace OvEditor::Core
{
	struct EditorToolHost;

	/**
	* Base class of every editor tool.
	*
	* A tool is a self-contained feature of the editor (Build panel logic, asset watcher, gizmo...).
	* Tools are registered in an EditorToolRegistry, receive an EditorToolHost when attached, and
	* talk to each other exclusively through the EditorEventBus. Adding a feature therefore never
	* requires modifying the editor itself.
	*/
	class IEditorTool
	{
	public:
		virtual ~IEditorTool() = default;

		/**
		* Returns the unique name of the tool
		*/
		virtual std::string GetName() const = 0;

		/**
		* Returns the category used to group tools in the UI
		*/
		virtual std::string GetCategory() const { return "General"; }

		/**
		* Returns the display priority of the tool (Lower values come first)
		*/
		virtual int GetPriority() const { return 100; }

		/**
		* Returns true if the tool cannot be disabled
		*/
		virtual bool IsRequired() const { return false; }

		/**
		* Called when the tool is attached to the editor
		* @param p_host
		*/
		virtual void OnAttach(EditorToolHost& p_host) { static_cast<void>(p_host); }

		/**
		* Called when the tool is detached from the editor
		*/
		virtual void OnDetach() {}

		/**
		* Called every frame while the tool is enabled
		* @param p_deltaTime
		*/
		virtual void OnUpdate(float p_deltaTime) { static_cast<void>(p_deltaTime); }

		/**
		* Called every frame to draw the tool UI, if the tool has one
		*/
		virtual void OnDraw() {}
	};
}
