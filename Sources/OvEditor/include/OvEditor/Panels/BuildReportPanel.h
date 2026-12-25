/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <OvUI/Panels/PanelWindow.h>
#include <OvUI/Widgets/Layout/Group.h>
#include <OvUI/Widgets/Texts/Text.h>

namespace OvCore::BuildSystem
{
	class BuildReport;
}

namespace OvEditor::Panels
{
	/**
	* Displays the result of the last build: stages, timing and messages.
	*/
	class BuildReportPanel : public OvUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		BuildReportPanel(
			const std::string& p_title,
			bool p_opened,
			const OvUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Updates the displayed report (Does nothing when the report did not change)
		* @param p_report
		*/
		void SetReport(const OvCore::BuildSystem::BuildReport* p_report);

		/**
		* Refreshes the displayed report
		*/
		void Refresh();

	private:
		const OvCore::BuildSystem::BuildReport* m_report = nullptr;
		std::string m_lastSignature;
		OvUI::Widgets::Texts::Text& m_summary;
		OvUI::Widgets::Layout::Group& m_details;
	};
}
