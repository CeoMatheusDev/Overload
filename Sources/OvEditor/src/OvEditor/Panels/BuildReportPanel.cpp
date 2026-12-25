/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <format>

#include <OvCore/BuildSystem/BuildReport.h>
#include <OvEditor/Panels/BuildReportPanel.h>

namespace
{
	constexpr std::string_view kNoReportText = "No build has been executed yet.";
}

OvEditor::Panels::BuildReportPanel::BuildReportPanel(
	const std::string& p_title,
	bool p_opened,
	const OvUI::Settings::PanelWindowSettings& p_windowSettings
) : PanelWindow(p_title, p_opened, p_windowSettings),
	m_summary(CreateWidget<OvUI::Widgets::Texts::Text>(std::string{ kNoReportText })),
	m_details(CreateWidget<OvUI::Widgets::Layout::Group>())
{
}

void OvEditor::Panels::BuildReportPanel::SetReport(const OvCore::BuildSystem::BuildReport* p_report)
{
	if (p_report == m_report)
	{
		return;
	}

	m_report = p_report;
	m_lastSignature.clear();
	Refresh();
}

void OvEditor::Panels::BuildReportPanel::Refresh()
{
	m_details.RemoveAllWidgets();

	if (!m_report)
	{
		m_summary.content = std::string{ kNoReportText };
		m_lastSignature.clear();
		return;
	}

	const auto signature = std::format(
		"{}-{}-{}",
		m_report->GetTimestamp(),
		m_report->GetErrorCount(),
		m_report->GetStages().size()
	);

	if (signature == m_lastSignature)
	{
		return;
	}

	m_lastSignature = signature;
	m_summary.content = m_report->GetSummary();

	for (const auto& stage : m_report->GetStages())
	{
		m_details.CreateWidget<OvUI::Widgets::Texts::Text>(
			std::format(
				"[{}] {} ({} files, {} ms)",
				OvCore::BuildSystem::GetBuildStageStatusName(stage.status),
				stage.name,
				stage.filesProcessed,
				stage.durationMs
			)
		);
	}

	for (const auto& message : m_report->GetMessages())
	{
		m_details.CreateWidget<OvUI::Widgets::Texts::Text>(
			std::format("[{}] {}: {}", message.stage, OvCore::BuildSystem::GetBuildMessageSeverityName(message.severity), message.message)
		);
	}
}
