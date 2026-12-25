/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <chrono>
#include <ctime>
#include <exception>
#include <fstream>
#include <system_error>

#include <OvDebug/Logger.h>
#include <OvCore/AssetSystem/AssetDatabase.h>
#include <OvCore/BuildSystem/BuildManifest.h>
#include <OvCore/BuildSystem/BuildPipeline.h>
#include <OvCore/BuildSystem/FileOperations.h>

namespace
{
	using namespace OvCore::BuildSystem;

	constexpr std::string_view kManifestFileName = BuildManifest::kFileName;
	constexpr std::string_view kReportFileName = "Data/build_report.json";
	constexpr std::string_view kSummaryFileName = "Data/build_summary.txt";

	std::string ToGeneric(const std::filesystem::path& p_path)
	{
		return p_path.generic_string();
	}

	bool ShouldStageFile(const BuildSettings& p_settings, const std::filesystem::path& p_relativePath)
	{
		const auto fileName = p_relativePath.filename().string();

		if (fileName.empty() || fileName.front() == '.')
		{
			return false;
		}

		if (p_relativePath.extension() == OvCore::AssetSystem::AssetDatabase::kMetaExtension)
		{
			return false;
		}

		if (fileName == OvCore::AssetSystem::AssetDatabase::kDatabaseFileName)
		{
			return false;
		}

		return !p_settings.IsExcluded(ToGeneric(p_relativePath));
	}

	/**
	* 1. Verifies that the settings and the asset database are consistent.
	*/
	class ValidateProjectStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Validate project"; }

		bool Execute(BuildContext& p_context) override
		{
			auto& report = p_context.report;

			std::string error;

			if (!p_context.settings.IsValid(error))
			{
				report.AddError(error);
				return false;
			}

			report.AddInfo("Build target: " + p_context.settings.projectName + " (" +
				std::string{ GetBuildConfigurationName(p_context.settings.configuration) } + ", " +
				std::string{ GetPlatformName() } + ")");

			if (p_context.assetDatabase)
			{
				const auto validation = p_context.assetDatabase->Validate();

				for (const auto& reference : validation.missingReferences)
				{
					report.AddError(
						"\"" + reference.ownerPath + "\" references the missing asset " + std::to_string(reference.missingGUID) + "."
					);
				}

				for (const auto& unresolvedPath : validation.unresolvedPaths)
				{
					report.AddWarning(unresolvedPath);
				}

				for (const auto& cycle : validation.cycles)
				{
					report.AddWarning("Cyclic dependency: " + cycle);
				}

				for (const auto& duplicate : validation.duplicateGUIDs)
				{
					report.AddWarning("Duplicated GUID: " + duplicate);
				}

				for (const auto& orphan : validation.orphanMetadata)
				{
					report.AddWarning("Orphan metadata file: " + orphan);
				}

				if (p_context.assetDatabase->GetGUID(p_context.settings.startScene) == 0)
				{
					report.AddWarning("The start scene is not registered in the asset database.");
				}
			}
			else
			{
				report.AddWarning("No asset database was provided: references cannot be validated.");
			}

			if (!p_context.settings.startScene.ends_with(".ovscene"))
			{
				report.AddWarning("The start scene does not use the .ovscene extension.");
			}

			if (p_context.settings.executableName.find_first_of("\\/:*?\"<>|") != std::string::npos)
			{
				report.AddError("The executable name contains characters that are not allowed in a file name.");
			}

			return report.GetErrorCount() == 0;
		}
	};

	/**
	* 2. Creates a clean output folder and writes the runtime settings.
	*/
	class PrepareOutputStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Prepare output"; }

		bool Execute(BuildContext& p_context) override
		{
			const auto& settings = p_context.settings;
			auto& report = p_context.report;

			const auto output = settings.outputDirectory;

			if (settings.cleanOutputDirectory && !FileOperations::Remove(output))
			{
				report.AddError("Failed to clean the output folder \"" + output.string() + "\".");
				return false;
			}

			for (const auto& directory : { output, output / "Data", output / "Data" / "User", output / "Data" / "User" / "Assets", output / "Data" / "Engine" })
			{
				if (!FileOperations::EnsureDirectory(directory))
				{
					report.AddError("Failed to create the directory \"" + directory.string() + "\".");
					return false;
				}
			}

			const auto gameIniPath = output / "Data" / "User" / "Game.ini";

			std::ofstream gameIni(gameIniPath, std::ios::trunc);

			if (!gameIni)
			{
				report.AddError("Failed to write the runtime settings \"" + gameIniPath.string() + "\".");
				return false;
			}

			for (const auto& [key, value] : settings.projectSettings)
			{
				gameIni << key << '=' << value << '\n';
			}

			report.AddInfo("Runtime settings written to Data/User/Game.ini.");

			return true;
		}
	};

	/**
	* 3. Copies the project assets into Data/User/Assets.
	*/
	class StageProjectAssetsStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Stage project assets"; }

		bool Execute(BuildContext& p_context) override
		{
			const auto& settings = p_context.settings;
			auto& report = p_context.report;

			const auto outputAssets = settings.outputDirectory / "Data" / "User" / "Assets";

			const auto stats = FileOperations::CopyDirectory(
				settings.projectAssetsPath,
				outputAssets,
				[&settings](const std::filesystem::path& p_relativePath)
				{
					return ShouldStageFile(settings, p_relativePath);
				},
				settings.overwriteExistingFiles
			);

			p_context.stageFilesProcessed += stats.filesCopied;
			p_context.stageBytesProcessed += stats.bytesCopied;

			for (const auto& failedFile : stats.failedFiles)
			{
				report.AddError("Failed to copy asset \"" + ToGeneric(failedFile) + "\".");
			}

			if (stats.filesCopied == 0)
			{
				report.AddError("No project asset was staged.");
				return false;
			}

			std::error_code error;

			for (const auto& entry : std::filesystem::recursive_directory_iterator(settings.projectAssetsPath, std::filesystem::directory_options::skip_permission_denied, error))
			{
				if (error || !entry.is_regular_file(error))
				{
					continue;
				}

				const auto relativePath = entry.path().lexically_relative(settings.projectAssetsPath);

				if (!ShouldStageFile(settings, relativePath))
				{
					continue;
				}

				p_context.stagedAssets[ToGeneric(relativePath)] = static_cast<uint64_t>(entry.file_size(error));
			}

			report.AddInfo(std::to_string(stats.filesCopied) + " project assets staged (" + std::to_string(stats.bytesCopied / 1024) + " KB).");

			return p_context.report.GetErrorCount() == 0;
		}
	};

	/**
	* 4. Copies the engine assets into Data/Engine.
	*/
	class StageEngineAssetsStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Stage engine assets"; }

		bool Execute(BuildContext& p_context) override
		{
			const auto& settings = p_context.settings;
			auto& report = p_context.report;

			if (!settings.includeEngineAssets)
			{
				report.AddInfo("Engine assets are excluded from this build.");
				return true;
			}

			const auto stats = FileOperations::CopyDirectory(
				settings.engineAssetsPath,
				settings.outputDirectory / "Data" / "Engine",
				[](const std::filesystem::path& p_relativePath)
				{
					const auto fileName = p_relativePath.filename().string();
					return !fileName.empty() && fileName.front() != '.' &&
						p_relativePath.extension() != OvCore::AssetSystem::AssetDatabase::kMetaExtension;
				},
				settings.overwriteExistingFiles
			);

			p_context.stageFilesProcessed += stats.filesCopied;
			p_context.stageBytesProcessed += stats.bytesCopied;

			for (const auto& failedFile : stats.failedFiles)
			{
				report.AddError("Failed to copy engine asset \"" + ToGeneric(failedFile) + "\".");
			}

			std::error_code error;

			for (const auto& entry : std::filesystem::recursive_directory_iterator(settings.engineAssetsPath, std::filesystem::directory_options::skip_permission_denied, error))
			{
				if (error || !entry.is_regular_file(error))
				{
					continue;
				}

				const auto relativePath = entry.path().lexically_relative(settings.engineAssetsPath);

				p_context.stagedEngineAssets[":" + ToGeneric(relativePath)] = static_cast<uint64_t>(entry.file_size(error));
			}

			report.AddInfo(std::to_string(stats.filesCopied) + " engine assets staged (" + std::to_string(stats.bytesCopied / 1024) + " KB).");

			return report.GetErrorCount() == 0;
		}
	};

	/**
	* 5. Copies the engine binaries and renames the executable.
	*/
	class StageBinariesStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Stage binaries"; }

		bool Execute(BuildContext& p_context) override
		{
			const auto& settings = p_context.settings;
			auto& report = p_context.report;

			if (settings.binariesPath.empty() || !std::filesystem::exists(settings.binariesPath))
			{
				const std::string message =
					"Engine binaries folder not found (\"" + settings.binariesPath.string() +
					"\"). Build the game target for the \"" +
					std::string{ GetBuildConfigurationName(settings.configuration) } + "\" configuration first.";

				if (settings.allowMissingBinaries)
				{
					report.AddWarning(message);
					return true;
				}

				report.AddError(message);
				return false;
			}

			const auto sourceBinary = settings.binariesPath / settings.GetSourceBinaryFileName();

			if (!std::filesystem::exists(sourceBinary))
			{
				const std::string message =
					"Engine executable \"" + sourceBinary.string() + "\" was not found.";

				if (settings.allowMissingBinaries)
				{
					report.AddWarning(message);
					return true;
				}

				report.AddError(message);
				return false;
			}

			const auto stats = FileOperations::CopyDirectory(
				settings.binariesPath,
				settings.outputDirectory,
				{},
				settings.overwriteExistingFiles
			);

			p_context.stageFilesProcessed += stats.filesCopied;
			p_context.stageBytesProcessed += stats.bytesCopied;

			for (const auto& failedFile : stats.failedFiles)
			{
				report.AddError("Failed to copy binary \"" + ToGeneric(failedFile) + "\".");
			}

			const auto targetBinary = settings.outputDirectory / settings.GetExecutableFileName();

			if (settings.GetSourceBinaryFileName() != settings.GetExecutableFileName())
			{
				if (!FileOperations::CopyFile(sourceBinary, targetBinary, true))
				{
					report.AddError("Failed to create the executable \"" + targetBinary.string() + "\".");
					return false;
				}

				FileOperations::Remove(settings.outputDirectory / settings.GetSourceBinaryFileName());
			}

#if !defined(_WIN32)
			std::error_code error;
			std::filesystem::permissions(
				targetBinary,
				std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec | std::filesystem::perms::others_exec,
				std::filesystem::perm_options::add,
				error
			);
#endif

			report.AddInfo("Executable produced: " + targetBinary.filename().string());

			return report.GetErrorCount() == 0;
		}
	};

	/**
	* 6. Writes the manifest describing the build.
	*/
	class WriteManifestStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Write manifest"; }

		bool Execute(BuildContext& p_context) override
		{
			auto& report = p_context.report;
			const auto& settings = p_context.settings;

			BuildManifest manifest;
			manifest.projectName = settings.projectName;
			manifest.engineVersion = std::string{ GetEngineVersion() };
			manifest.configuration = std::string{ GetBuildConfigurationName(settings.configuration) };
			manifest.platform = std::string{ GetPlatformName() };
			manifest.startScene = settings.startScene;
			manifest.buildTimestamp = BuildPipeline::GetCurrentTimestamp();

			const auto makeAsset = [&p_context](const std::string& p_resourcePath, uint64_t p_size)
			{
				BuildManifestAsset asset;
				asset.path = p_resourcePath;
				asset.size = p_size;

				if (p_context.assetDatabase)
				{
					if (const auto* metadata = p_context.assetDatabase->GetMetadataByResourcePath(p_resourcePath))
					{
						asset.guid = metadata->guid;
						asset.type = std::string{ OvCore::AssetSystem::GetAssetTypeName(metadata->type) };
					}
				}

				return asset;
			};

			for (const auto& [path, size] : p_context.stagedAssets)
			{
				manifest.assets.push_back(makeAsset(path, size));
			}

			for (const auto& [path, size] : p_context.stagedEngineAssets)
			{
				manifest.engineAssets.push_back(makeAsset(path, size));
			}

			const auto manifestPath = settings.outputDirectory / std::filesystem::path{ kManifestFileName };

			if (!manifest.WriteToFile(manifestPath))
			{
				report.AddError("Failed to write the build manifest \"" + manifestPath.string() + "\".");
				return false;
			}

			report.AddInfo(
				"Manifest written (" + std::to_string(manifest.assets.size()) + " project assets, " +
				std::to_string(manifest.engineAssets.size()) + " engine assets)."
			);

			return true;
		}
	};

	/**
	* 7. Verifies that the build is standalone and complete.
	*/
	class VerifyBuildStage final : public IBuildStage
	{
	public:
		std::string GetName() const override { return "Verify build"; }

		bool Execute(BuildContext& p_context) override
		{
			const auto& settings = p_context.settings;
			auto& report = p_context.report;

			const auto executable = settings.outputDirectory / settings.GetExecutableFileName();

			if (!std::filesystem::exists(executable))
			{
				if (settings.allowMissingBinaries)
				{
					report.AddWarning("The executable is missing from the build (Allowed by the current settings).");
				}
				else
				{
					report.AddError("The build does not contain the executable \"" + executable.filename().string() + "\".");
				}
			}

			const auto startScene = settings.outputDirectory / "Data" / "User" / "Assets" / std::filesystem::path{ settings.startScene };

			if (!std::filesystem::exists(startScene))
			{
				report.AddError("The start scene is missing from the build output.");
			}

			const auto manifest = settings.outputDirectory / std::filesystem::path{ kManifestFileName };

			if (!std::filesystem::exists(manifest))
			{
				report.AddError("The build manifest is missing from the build output.");
				return false;
			}

			report.AddInfo(
				"Build size: " + std::to_string(FileOperations::GetDirectorySize(settings.outputDirectory) / (1024 * 1024)) +
				" MB (" + std::to_string(FileOperations::GetFileCount(settings.outputDirectory)) + " files)."
			);

			return report.GetErrorCount() == 0;
		}
	};
}

OvCore::BuildSystem::BuildPipeline& OvCore::BuildSystem::BuildPipeline::AddStage(std::unique_ptr<IBuildStage> p_stage)
{
	if (p_stage)
	{
		m_stages.push_back(std::move(p_stage));
	}

	return *this;
}

std::vector<std::string> OvCore::BuildSystem::BuildPipeline::GetStageNames() const
{
	std::vector<std::string> names;

	for (const auto& stage : m_stages)
	{
		names.push_back(stage->GetName());
	}

	return names;
}

bool OvCore::BuildSystem::BuildPipeline::Run(BuildContext& p_context) const
{
	using Clock = std::chrono::steady_clock;

	auto& report = p_context.report;

	report.SetOutputDirectory(p_context.settings.outputDirectory);
	report.SetTimestamp(GetCurrentTimestamp());

	bool succeeded = true;

	for (const auto& stage : m_stages)
	{
		if (p_context.IsCancellationRequested())
		{
			report.AddWarning("Build cancelled before stage \"" + stage->GetName() + "\".");
			succeeded = false;
			break;
		}

		const auto stageName = stage->GetName();
		report.BeginStage(stageName);

		p_context.stageFilesProcessed = 0;
		p_context.stageBytesProcessed = 0;

		const auto start = Clock::now();
		bool stageSucceeded = false;

		try
		{
			stageSucceeded = stage->Execute(p_context);
		}
		catch (const std::exception& exception)
		{
			report.AddError("Unhandled exception: " + std::string{ exception.what() });
		}
		catch (...)
		{
			report.AddError("Unhandled unknown exception.");
		}

		const auto durationMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();

		report.EndStage(
			stageSucceeded ? EBuildStageStatus::SUCCEEDED : EBuildStageStatus::FAILED,
			durationMs,
			p_context.stageFilesProcessed,
			p_context.stageBytesProcessed
		);

		if (p_context.progressCallback)
		{
			p_context.progressCallback(report);
		}

		if (!stageSucceeded)
		{
			succeeded = false;
			break;
		}
	}

	if (p_context.settings.writeReport && !p_context.settings.outputDirectory.empty())
	{
		const auto output = p_context.settings.outputDirectory;

		if (FileOperations::EnsureDirectory(output / "Data"))
		{
			report.WriteJson(output / std::filesystem::path{ kReportFileName });
			report.WriteText(output / std::filesystem::path{ kSummaryFileName });
		}
	}

	if (succeeded)
	{
		OVLOG_INFO("Build succeeded: " + p_context.settings.outputDirectory.string());
	}
	else
	{
		OVLOG_ERROR("Build failed: " + p_context.settings.outputDirectory.string());
	}

	return succeeded && report.Succeeded();
}

OvCore::BuildSystem::BuildPipeline OvCore::BuildSystem::BuildPipeline::CreateDefault()
{
	BuildPipeline pipeline;

	pipeline
		.AddStage(std::make_unique<ValidateProjectStage>())
		.AddStage(std::make_unique<PrepareOutputStage>())
		.AddStage(std::make_unique<StageProjectAssetsStage>())
		.AddStage(std::make_unique<StageEngineAssetsStage>())
		.AddStage(std::make_unique<StageBinariesStage>())
		.AddStage(std::make_unique<WriteManifestStage>())
		.AddStage(std::make_unique<VerifyBuildStage>());

	return pipeline;
}

std::string OvCore::BuildSystem::BuildPipeline::GetCurrentTimestamp()
{
	const std::time_t now = std::time(nullptr);
	std::tm utc{};

#if defined(_WIN32)
	gmtime_s(&utc, &now);
#else
	gmtime_r(&now, &utc);
#endif

	char buffer[32] = {};
	std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);

	return buffer;
}
