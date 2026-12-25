/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace OvUI::Core
{
	class UIManager;
}

namespace OvEditor::Core
{
	/**
	* Manages the docking layouts of the editor.
	*
	* Layouts are stored per project, in the user settings folder, so opening a project
	* restores the workspace exactly as it was left. Users can also create named layouts
	* (e.g. "Animation", "Debug") and switch between them at runtime.
	*/
	class LayoutManager
	{
	public:
		/** Name of the layout used when nothing else was saved */
		static constexpr std::string_view kDefaultLayoutName = "Default";

		/**
		* Creates a layout manager
		* @param p_uiManager
		*/
		explicit LayoutManager(OvUI::Core::UIManager& p_uiManager);

		/**
		* Initializes the manager and restores the most relevant layout.
		* @param p_layoutsRootFolder (Folder containing one sub-folder per project)
		* @param p_projectName
		* @param p_defaultLayoutPath (Layout shipped with the engine, used as a template)
		* @param p_preferredLayout (Layout to restore. Falls back to the project layout, then to the default template)
		*/
		void Initialize(
			const std::filesystem::path& p_layoutsRootFolder,
			const std::string& p_projectName,
			const std::filesystem::path& p_defaultLayoutPath,
			const std::string& p_preferredLayout = {}
		);

		/**
		* Saves the current layout under the given name
		* @param p_name
		*/
		bool SaveLayout(const std::string& p_name);

		/**
		* Loads the layout with the given name
		* @param p_name
		*/
		bool LoadLayout(const std::string& p_name);

		/**
		* Deletes the layout with the given name
		* @param p_name
		*/
		bool DeleteLayout(const std::string& p_name);

		/**
		* Restores the layout shipped with the engine and saves it as the project layout
		*/
		bool ResetToDefaultLayout();

		/**
		* Returns true if a layout with the given name exists for the current project
		* @param p_name
		*/
		bool LayoutExists(const std::string& p_name) const;

		/**
		* Returns the names of every layout of the current project (Sorted)
		*/
		std::vector<std::string> GetLayoutNames() const;

		/**
		* Returns the name of the layout currently applied
		*/
		const std::string& GetCurrentLayoutName() const;

		/**
		* Returns the absolute path of the given layout
		* @param p_name
		*/
		std::filesystem::path GetLayoutPath(const std::string& p_name) const;

		/**
		* Returns the folder containing the layouts of the current project
		*/
		std::filesystem::path GetProjectLayoutFolder() const;

		/**
		* Returns true if the manager has been initialized
		*/
		bool IsInitialized() const;

		/**
		* Saves the current layout before shutting down
		*/
		void Shutdown();

	private:
		std::string SanitizeLayoutName(const std::string& p_name) const;

	private:
		OvUI::Core::UIManager& m_uiManager;
		std::filesystem::path m_layoutsRootFolder;
		std::filesystem::path m_defaultLayoutPath;
		std::string m_projectName;
		std::string m_currentLayout;
		bool m_initialized = false;
	};
}
