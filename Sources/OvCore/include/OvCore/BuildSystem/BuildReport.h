/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace OvCore::BuildSystem
{
	/**
	* Severity of a message emitted during a build.
	*/
	enum class EBuildMessageSeverity : int
	{
		INFO = 0,
		WARNING,
		ERROR
	};

	/**
	* Execution status of a build stage.
	*/
	enum class EBuildStageStatus : int
	{
		PENDING = 0,
		RUNNING,
		SUCCEEDED,
		FAILED,
		SKIPPED
	};

	/**
	* Returns the canonical name of a stage status
	* @param p_status
	*/
	std::string_view GetBuildStageStatusName(EBuildStageStatus p_status);

	/**
	* Returns the canonical name of a message severity
	* @param p_severity
	*/
	std::string_view GetBuildMessageSeverityName(EBuildMessageSeverity p_severity);

	/**
	* A single message emitted by a build stage.
	*/
	struct BuildMessage
	{
		EBuildMessageSeverity severity = EBuildMessageSeverity::INFO;
		std::string stage;
		std::string message;
	};

	/**
	* Timing and statistics of a single stage.
	*/
	struct BuildStageResult
	{
		std::string name;
		EBuildStageStatus status = EBuildStageStatus::PENDING;
		double durationMs = 0.0;
		size_t filesProcessed = 0;
		uint64_t bytesProcessed = 0;
	};

	/**
	* Collects everything that happened during a build.
	*
	* The report is the only output of the pipeline that is guaranteed to exist,
	* which makes it usable by the editor (Build panel), by the console and by CI jobs.
	*/
	class BuildReport
	{
	public:
		/**
		* Starts a new stage
		* @param p_name
		*/
		void BeginStage(const std::string& p_name);

		/**
		* Ends the current stage
		* @param p_status
		* @param p_durationMs
		* @param p_filesProcessed
		* @param p_bytesProcessed
		*/
		void EndStage(
			EBuildStageStatus p_status,
			double p_durationMs,
			size_t p_filesProcessed = 0,
			uint64_t p_bytesProcessed = 0
		);

		/**
		* Adds a message to the report.
		* When no stage is given, the message is attached to the current stage.
		* @param p_severity
		* @param p_message
		* @param p_stage
		*/
		void AddMessage(EBuildMessageSeverity p_severity, const std::string& p_message, const std::string& p_stage = {});

		/**
		* Convenience wrappers around AddMessage
		*/
		void AddInfo(const std::string& p_message);
		void AddWarning(const std::string& p_message);
		void AddError(const std::string& p_message);

		/**
		* Returns true if the build completed without error
		*/
		bool Succeeded() const;

		/**
		* Returns the number of errors
		*/
		size_t GetErrorCount() const;

		/**
		* Returns the number of warnings
		*/
		size_t GetWarningCount() const;

		/**
		* Returns every stage result
		*/
		const std::vector<BuildStageResult>& GetStages() const;

		/**
		* Returns every message
		*/
		const std::vector<BuildMessage>& GetMessages() const;

		/**
		* Returns the messages of a given severity
		* @param p_severity
		*/
		std::vector<BuildMessage> GetMessages(EBuildMessageSeverity p_severity) const;

		/**
		* Returns the total build duration, in milliseconds
		*/
		double GetTotalDurationMs() const;

		/**
		* Returns the number of files produced by the build
		*/
		size_t GetTotalFiles() const;

		/**
		* Returns the number of bytes produced by the build
		*/
		uint64_t GetTotalBytes() const;

		/**
		* Defines the folder that received the build
		* @param p_outputDirectory
		*/
		void SetOutputDirectory(const std::filesystem::path& p_outputDirectory);

		/**
		* Returns the folder that received the build
		*/
		const std::filesystem::path& GetOutputDirectory() const;

		/**
		* Defines the timestamp of the build (Filled automatically by the pipeline)
		* @param p_timestamp
		*/
		void SetTimestamp(const std::string& p_timestamp);

		/**
		* Returns the timestamp of the build
		*/
		const std::string& GetTimestamp() const;

		/**
		* Returns a human readable summary of the build
		*/
		std::string GetSummary() const;

		/**
		* Writes the report as JSON
		* @param p_path
		*/
		bool WriteJson(const std::filesystem::path& p_path) const;

		/**
		* Writes the report as plain text
		* @param p_path
		*/
		bool WriteText(const std::filesystem::path& p_path) const;

	private:
		std::vector<BuildStageResult> m_stages;
		std::vector<BuildMessage> m_messages;
		std::filesystem::path m_outputDirectory;
		std::string m_timestamp;
		std::string m_currentStage;
	};
}
