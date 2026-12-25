/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

#include <OvEditor/Core/IEditorTool.h>

namespace OvEditor::Core
{
	struct EditorToolHost;

	/**
	* Stores, orders and drives the editor tools.
	*
	* The registry owns the tools, attaches them to the editor when they are registered
	* and keeps their enabled state. Everything else (Panels, menu entries, rendering)
	* is the responsibility of the tools themselves.
	*/
	class EditorToolRegistry
	{
	public:
		EditorToolRegistry() = default;

		EditorToolRegistry(const EditorToolRegistry&) = delete;
		EditorToolRegistry& operator=(const EditorToolRegistry&) = delete;

		/**
		* Registers and attaches a tool
		* @param p_tool
		* @param p_host (The tool is attached immediately when a host is provided)
		*/
		IEditorTool& Register(std::unique_ptr<IEditorTool> p_tool, EditorToolHost* p_host = nullptr);

		/**
		* Creates, registers and attaches a tool
		* @param p_args (Forwarded to the tool constructor)
		*/
		template<typename T, typename... Args>
		T& Register(EditorToolHost* p_host, Args&&... p_args)
		{
			static_assert(std::is_base_of<IEditorTool, T>::value, "T should derive from IEditorTool");

			auto tool = std::make_unique<T>(std::forward<Args>(p_args)...);
			return static_cast<T&>(Register(std::move(tool), p_host));
		}

		/**
		* Detaches and destroys the tool with the given name. Returns true on success.
		* @param p_name
		*/
		bool Unregister(const std::string& p_name);

		/**
		* Returns the tool with the given name (Or nullptr on failure)
		* @param p_name
		*/
		IEditorTool* GetTool(const std::string& p_name) const;

		/**
		* Returns the tool with the given name casted to T (Or nullptr on failure)
		* @param p_name
		*/
		template<typename T>
		T* GetToolAs(const std::string& p_name) const
		{
			return dynamic_cast<T*>(GetTool(p_name));
		}

		/**
		* Returns every tool, sorted by priority then by name
		*/
		std::vector<IEditorTool*> GetTools() const;

		/**
		* Returns the names of every registered tool, in display order
		*/
		std::vector<std::string> GetToolNames() const;

		/**
		* Attaches every registered tool to the given host
		* @param p_host
		*/
		void AttachAll(EditorToolHost& p_host);

		/**
		* Detaches every attached tool
		*/
		void DetachAll();

		/**
		* Updates every enabled tool
		* @param p_deltaTime
		*/
		void Update(float p_deltaTime);

		/**
		* Draws the UI of every enabled tool
		*/
		void Draw();

		/**
		* Enables or disables a tool. Required tools cannot be disabled.
		* @param p_name
		* @param p_enabled
		*/
		bool SetEnabled(const std::string& p_name, bool p_enabled);

		/**
		* Returns true if the given tool is enabled
		* @param p_name
		*/
		bool IsEnabled(const std::string& p_name) const;

		/**
		* Returns the number of registered tools
		*/
		size_t GetToolCount() const;

		/**
		* Returns true if the tools have been attached to the editor
		*/
		bool IsAttached() const;

	private:
		struct ToolEntry
		{
			std::unique_ptr<IEditorTool> tool;
			bool enabled = true;
		};

		std::vector<ToolEntry> m_tools;
		std::unordered_set<std::string> m_disabledTools;
		EditorToolHost* m_host = nullptr;
		bool m_attached = false;
	};
}
