/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

#include <OvCore/BuildSystem/BuildReport.h>

namespace
{
	constexpr std::string_view kUnknownStage = "General";

	std::string EscapeJson(const std::string& p_value)
	{
		std::string escaped;
		escaped.reserve(p_value.size());

		for (char character : p_value)
		{
			switch (character)
			{
			case '"': escaped += "\\\""; break;
			case '\\': escaped += "\\\\"; break;
			case '\n': escaped += "\\n"; break;
			case '\r': escaped += "\\r"; break;
			case '\t': escaped += "\\t"; break;
			default: escaped += character; break;
			}
		}

		return escaped;
	}

	std::string FormatDouble(double p_value)
	{
		std::ostringstream stream;
		stream << std::fixed << std::setprecision(2) << p_value;
		return stream.str();
	}
}

std::string_view OvCore::BuildSystem::GetBuildStageStatusName(EBuildStageStatus p_status)
{
	switch (p_status)
	{
	case EBuildStageStatus::PENDING: return "Pending";
	case EBuildStageStatus::RUNNING: return "Running";
	case EBuildStageStatus::SUCCEEDED: return "Succeeded";
	case EBuildStageStatus::FAILED: return "Failed";
	case EBuildStageStatus::SKIPPED: return "Skipped";
	}

	return "Unknown";
}

std::string_view OvCore::BuildSystem::GetBuildMessageSeverityName(EBuildMessageSeverity p_severity)
{
	switch (p_severity)
	{
	case EBuildMessageSeverity::INFO: return "Info";
	case EBuildMessageSeverity::WARNING: return "Warning";
	case EBuildMessageSeverity::ERROR: return "Error";
	}

	return "Info";
}

void OvCore::BuildSystem::BuildReport::BeginStage(const std::string& p_name)
{
	m_currentStage = p_name;
	m_stages.push_back(BuildStageResult{ p_name, EBuildStageStatus::RUNNING });
}

void OvCore::BuildSystem::BuildReport::EndStage(
	EBuildStageStatus p_status,
	double p_durationMs,
	size_t p_filesProcessed,
	uint64_t p_bytesProcessed
)
{
	if (m_stages.empty())
	{
		return;
	}

	auto& stage = m_stages.back();
	stage.status = p_status;
	stage.durationMs = p_durationMs;
	stage.filesProcessed = p_filesProcessed;
	stage.bytesProcessed = p_bytesProcessed;

	m_currentStage.clear();
}

void OvCore::BuildSystem::BuildReport::AddMessage(
	EBuildMessageSeverity p_severity,
	const std::string& p_message,
	const std::string& p_stage
)
{
	const std::string stage = !p_stage.empty()
		? p_stage
		: (m_currentStage.empty() ? std::string{ kUnknownStage } : m_currentStage);

	m_messages.push_back(BuildMessage{ p_severity, stage, p_message });
}

void OvCore::BuildSystem::BuildReport::AddInfo(const std::string& p_message)
{
	AddMessage(EBuildMessageSeverity::INFO, p_message);
}

void OvCore::BuildSystem::BuildReport::AddWarning(const std::string& p_message)
{
	AddMessage(EBuildMessageSeverity::WARNING, p_message);
}

void OvCore::BuildSystem::BuildReport::AddError(const std::string& p_message)
{
	AddMessage(EBuildMessageSeverity::ERROR, p_message);
}

bool OvCore::BuildSystem::BuildReport::Succeeded() const
{
	return GetErrorCount() == 0 && !m_stages.empty();
}

size_t OvCore::BuildSystem::BuildReport::GetErrorCount() const
{
	return static_cast<size_t>(std::count_if(m_messages.begin(), m_messages.end(), [](const BuildMessage& p_message)
	{
		return p_message.severity == EBuildMessageSeverity::ERROR;
	}));
}

size_t OvCore::BuildSystem::BuildReport::GetWarningCount() const
{
	return static_cast<size_t>(std::count_if(m_messages.begin(), m_messages.end(), [](const BuildMessage& p_message)
	{
		return p_message.severity == EBuildMessageSeverity::WARNING;
	}));
}

const std::vector<OvCore::BuildSystem::BuildStageResult>& OvCore::BuildSystem::BuildReport::GetStages() const
{
	return m_stages;
}

const std::vector<OvCore::BuildSystem::BuildMessage>& OvCore::BuildSystem::BuildReport::GetMessages() const
{
	return m_messages;
}

std::vector<OvCore::BuildSystem::BuildMessage> OvCore::BuildSystem::BuildReport::GetMessages(
	EBuildMessageSeverity p_severity
) const
{
	std::vector<BuildMessage> messages;

	for (const auto& message : m_messages)
	{
		if (message.severity == p_severity)
		{
			messages.push_back(message);
		}
	}

	return messages;
}

double OvCore::BuildSystem::BuildReport::GetTotalDurationMs() const
{
	double total = 0.0;

	for (const auto& stage : m_stages)
	{
		total += stage.durationMs;
	}

	return total;
}

size_t OvCore::BuildSystem::BuildReport::GetTotalFiles() const
{
	size_t total = 0;

	for (const auto& stage : m_stages)
	{
		total += stage.filesProcessed;
	}

	return total;
}

uint64_t OvCore::BuildSystem::BuildReport::GetTotalBytes() const
{
	uint64_t total = 0;

	for (const auto& stage : m_stages)
	{
		total += stage.bytesProcessed;
	}

	return total;
}

void OvCore::BuildSystem::BuildReport::SetOutputDirectory(const std::filesystem::path& p_outputDirectory)
{
	m_outputDirectory = p_outputDirectory;
}

const std::filesystem::path& OvCore::BuildSystem::BuildReport::GetOutputDirectory() const
{
	return m_outputDirectory;
}

void OvCore::BuildSystem::BuildReport::SetTimestamp(const std::string& p_timestamp)
{
	m_timestamp = p_timestamp;
}

const std::string& OvCore::BuildSystem::BuildReport::GetTimestamp() const
{
	return m_timestamp;
}

std::string OvCore::BuildSystem::BuildReport::GetSummary() const
{
	std::string summary;

	summary += "Build " + std::string{ Succeeded() ? "succeeded" : "failed" };
	summary += " in " + FormatDouble(GetTotalDurationMs()) + " ms";

	if (!m_outputDirectory.empty())
	{
		summary += " (" + m_outputDirectory.string() + ")";
	}

	summary += "\n";
	summary += std::to_string(m_stages.size()) + " stages, " +
		std::to_string(GetTotalFiles()) + " files, " +
		std::to_string(GetTotalBytes() / 1024) + " KB, " +
		std::to_string(GetErrorCount()) + " errors, " +
		std::to_string(GetWarningCount()) + " warnings\n";

	for (const auto& stage : m_stages)
	{
		summary += std::string{ "  - " } + stage.name + ": " + std::string{ GetBuildStageStatusName(stage.status) } +
			" (" + FormatDouble(stage.durationMs) + " ms)\n";
	}

	for (const auto& message : m_messages)
	{
		summary += std::string{ "[" } + std::string{ GetBuildMessageSeverityName(message.severity) } + "] " +
			message.stage + ": " + message.message + "\n";
	}

	return summary;
}

bool OvCore::BuildSystem::BuildReport::WriteJson(const std::filesystem::path& p_path) const
{
	std::error_code error;
	std::filesystem::create_directories(p_path.parent_path(), error);

	std::ofstream stream(p_path, std::ios::trunc);

	if (!stream)
	{
		return false;
	}

	stream << "{\n";
	stream << "  \"succeeded\": " << (Succeeded() ? "true" : "false") << ",\n";
	stream << "  \"timestamp\": \"" << EscapeJson(m_timestamp) << "\",\n";
	stream << "  \"output_directory\": \"" << EscapeJson(m_outputDirectory.generic_string()) << "\",\n";
	stream << "  \"total_duration_ms\": " << FormatDouble(GetTotalDurationMs()) << ",\n";
	stream << "  \"total_files\": " << GetTotalFiles() << ",\n";
	stream << "  \"total_bytes\": " << GetTotalBytes() << ",\n";
	stream << "  \"stages\": [\n";

	for (size_t index = 0; index < m_stages.size(); ++index)
	{
		const auto& stage = m_stages[index];
		stream << "    { \"name\": \"" << EscapeJson(stage.name) << "\", \"status\": \""
			<< GetBuildStageStatusName(stage.status) << "\", \"duration_ms\": " << FormatDouble(stage.durationMs)
			<< ", \"files\": " << stage.filesProcessed << ", \"bytes\": " << stage.bytesProcessed << " }"
			<< (index + 1 < m_stages.size() ? "," : "") << "\n";
	}

	stream << "  ],\n  \"messages\": [\n";

	for (size_t index = 0; index < m_messages.size(); ++index)
	{
		const auto& message = m_messages[index];
		stream << "    { \"severity\": \"" << GetBuildMessageSeverityName(message.severity) << "\", \"stage\": \""
			<< EscapeJson(message.stage) << "\", \"message\": \"" << EscapeJson(message.message) << "\" }"
			<< (index + 1 < m_messages.size() ? "," : "") << "\n";
	}

	stream << "  ]\n}\n";

	return true;
}

bool OvCore::BuildSystem::BuildReport::WriteText(const std::filesystem::path& p_path) const
{
	std::error_code error;
	std::filesystem::create_directories(p_path.parent_path(), error);

	std::ofstream stream(p_path, std::ios::trunc);

	if (!stream)
	{
		return false;
	}

	stream << GetSummary();
	return true;
}
