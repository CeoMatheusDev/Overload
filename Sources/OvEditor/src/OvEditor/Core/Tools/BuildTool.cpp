/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <utility>

#include <OvDebug/Logger.h>
#include <OvEditor/Core/EditorEventBus.h>
#include <OvEditor/Core/EditorEvents.h>
#include <OvEditor/Core/EditorToolHost.h>
#include <OvEditor/Core/Tools/BuildTool.h>

std::string OvEditor::Core::Tools::BuildTool::GetName() const
{
	return std::string{ kToolName };
}

std::string OvEditor::Core::Tools::BuildTool::GetCategory() const
{
	return "Pipeline";
}

int OvEditor::Core::Tools::BuildTool::GetPriority() const
{
	return 10;
}

void OvEditor::Core::Tools::BuildTool::OnAttach(EditorToolHost& p_host)
{
	m_host = &p_host;
}

void OvEditor::Core::Tools::BuildTool::OnDetach()
{
	m_host = nullptr;
}

bool OvEditor::Core::Tools::BuildTool::Build(
	const OvCore::BuildSystem::BuildSettings& p_settings,
	OvCore::AssetSystem::AssetDatabase* p_assetDatabase
)
{
	if (m_building)
	{
		OVLOG_WARNING("A build is already running.");
		return false;
	}

	m_context = OvCore::BuildSystem::BuildContext{};
	m_context.settings = p_settings;
	m_context.assetDatabase = p_assetDatabase;
	m_context.progressCallback = [](const OvCore::BuildSystem::BuildReport& p_report)
	{
		if (p_report.GetStages().empty())
		{
			return;
		}

		const auto& stage = p_report.GetStages().back();
		OVLOG_INFO(
			std::string{ "Build stage \"" } + stage.name + "\": " +
			std::string{ OvCore::BuildSystem::GetBuildStageStatusName(stage.status) }
		);
	};

	OVLOG_INFO("Build started: " + p_settings.projectName + " -> " + p_settings.outputDirectory.string());

	m_building = true;
	const bool succeeded = m_pipeline.Run(m_context);
	m_building = false;
	m_hasReport = true;

	for (const auto& error : m_context.report.GetMessages(OvCore::BuildSystem::EBuildMessageSeverity::ERROR))
	{
		OVLOG_ERROR("[" + error.stage + "] " + error.message);
	}

	for (const auto& warning : m_context.report.GetMessages(OvCore::BuildSystem::EBuildMessageSeverity::WARNING))
	{
		OVLOG_WARNING("[" + warning.stage + "] " + warning.message);
	}

	if (m_host)
	{
		m_host->events.Publish(BuildFinishedEvent{ &m_context.report, succeeded });
	}

	return succeeded;
}

bool OvEditor::Core::Tools::BuildTool::IsBuilding() const
{
	return m_building;
}

bool OvEditor::Core::Tools::BuildTool::HasReport() const
{
	return m_hasReport;
}

const OvCore::BuildSystem::BuildReport& OvEditor::Core::Tools::BuildTool::GetLastReport() const
{
	return m_context.report;
}

void OvEditor::Core::Tools::BuildTool::SetLastReport(OvCore::BuildSystem::BuildReport p_report)
{
	m_context.report = std::move(p_report);
	m_hasReport = true;
}

void OvEditor::Core::Tools::BuildTool::ClearReport()
{
	m_context.report = OvCore::BuildSystem::BuildReport{};
	m_hasReport = false;
}
