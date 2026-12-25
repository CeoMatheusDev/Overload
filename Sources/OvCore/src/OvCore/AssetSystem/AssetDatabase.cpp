/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <chrono>
#include <fstream>
#include <system_error>
#include <unordered_set>

#include <tinyxml2.h>

#include <OvDebug/Logger.h>
#include <OvCore/AssetSystem/AssetDatabase.h>
#include <OvCore/AssetSystem/AssetDependencyScanner.h>
#include <OvCore/Helpers/XmlUtils.h>
#include <OvTools/Utils/GUID.h>

namespace
{
	using namespace OvCore::AssetSystem;

	constexpr std::string_view kMetaRootElement = "meta";
	constexpr std::string_view kDatabaseRootElement = "assetdb";

	bool IsHiddenEntry(const std::filesystem::path& p_path)
	{
		const auto fileName = p_path.filename().string();
		return !fileName.empty() && fileName.front() == '.';
	}

	uint64_t GetFileTimestamp(const std::filesystem::path& p_path)
	{
		std::error_code error;
		const auto timestamp = std::filesystem::last_write_time(p_path, error);

		return error ? 0 : static_cast<uint64_t>(timestamp.time_since_epoch().count());
	}

	std::string GetRelativePath(const std::filesystem::path& p_root, const std::filesystem::path& p_path)
	{
		return NormalizeRelativePath(p_path.lexically_relative(p_root).generic_string());
	}

	std::filesystem::path GetMetadataPathFor(const std::filesystem::path& p_assetPath)
	{
		return std::filesystem::path{ p_assetPath.string() + std::string{ AssetDatabase::kMetaExtension } };
	}

	bool IsSameContent(const AssetMetadata& p_lhs, const AssetMetadata& p_rhs)
	{
		return	p_lhs.contentHash == p_rhs.contentHash &&
				p_lhs.size == p_rhs.size &&
				p_lhs.type == p_rhs.type &&
				p_lhs.dependencies == p_rhs.dependencies &&
				p_lhs.unresolvedGUIDs == p_rhs.unresolvedGUIDs &&
				p_lhs.unresolvedReferences == p_rhs.unresolvedReferences;
	}
}

struct OvCore::AssetSystem::AssetDatabase::ScanState
{
	RefreshReport* report = nullptr;
	std::vector<AssetMetadata>* results = nullptr;
	std::vector<size_t>* assetsToScan = nullptr;
	std::unordered_map<uint64_t, std::string>* usedGUIDs = nullptr;
};

bool OvCore::AssetSystem::AssetDatabase::RefreshReport::HasChanges() const
{
	return !added.empty() || !modified.empty() || !removed.empty();
}

bool OvCore::AssetSystem::AssetDatabase::ValidationReport::IsValid() const
{
	return	missingReferences.empty() &&
			unresolvedPaths.empty() &&
			duplicateGUIDs.empty() &&
			cycles.empty();
}

std::string OvCore::AssetSystem::AssetDatabase::ValidationReport::ToString() const
{
	std::string summary;

	const auto appendSection = [&summary](const char* p_title, const auto& p_entries)
	{
		if (p_entries.empty())
		{
			return;
		}

		summary += std::string{ p_title } + " (" + std::to_string(p_entries.size()) + "):\n";

		for (const auto& entry : p_entries)
		{
			summary += "  - " + entry + "\n";
		}
	};

	appendSection("Duplicate GUIDs", duplicateGUIDs);
	appendSection("Orphan metadata", orphanMetadata);
	appendSection("Cyclic dependencies", cycles);
	appendSection("Unresolved paths", unresolvedPaths);

	if (!missingReferences.empty())
	{
		summary += "Missing references (" + std::to_string(missingReferences.size()) + "):\n";

		for (const auto& reference : missingReferences)
		{
			summary += "  - \"" + reference.ownerPath + "\" references missing asset " + std::to_string(reference.missingGUID) + "\n";
		}
	}

	return summary.empty() ? std::string{ "Asset database is valid." } : summary;
}

OvCore::AssetSystem::AssetDatabase::AssetDatabase(
	const std::filesystem::path& p_projectAssetsRoot,
	const std::filesystem::path& p_engineAssetsRoot
) :
	m_projectRoot{ std::filesystem::absolute(p_projectAssetsRoot).lexically_normal() },
	m_engineRoot{ p_engineAssetsRoot.empty() ? std::filesystem::path{} : std::filesystem::absolute(p_engineAssetsRoot).lexically_normal() }
{
}

OvCore::AssetSystem::AssetDatabase::~AssetDatabase() = default;

bool OvCore::AssetSystem::AssetDatabase::Initialize()
{
	Clear();

	if (m_projectRoot.empty() || !std::filesystem::exists(m_projectRoot))
	{
		OVLOG_ERROR("Failed to initialize the asset database: project assets folder \"" + m_projectRoot.string() + "\" does not exist.");
		return false;
	}

	LoadCache();

	const auto report = Refresh();

	if (!report.succeeded)
	{
		OVLOG_ERROR("Failed to initialize the asset database: " + report.error);
		return false;
	}

	OVLOG_INFO(
		"Asset database initialized (" + std::to_string(report.assetCount) + " assets, " +
		std::to_string(report.added.size()) + " added, " +
		std::to_string(report.modified.size()) + " modified, " +
		std::to_string(report.removed.size()) + " removed)"
	);

	m_initialized = true;
	return true;
}

void OvCore::AssetSystem::AssetDatabase::Clear()
{
	m_assets.clear();
	m_guidToIndex.clear();
	m_pathToIndex.clear();
	m_reverseDependencies.clear();
	m_duplicateGUIDs.clear();
	m_initialized = false;
}

bool OvCore::AssetSystem::AssetDatabase::IsInitialized() const
{
	return m_initialized;
}

OvCore::AssetSystem::AssetDatabase::RefreshReport OvCore::AssetSystem::AssetDatabase::Refresh()
{
	return Refresh(RefreshOptions{});
}

OvCore::AssetSystem::AssetDatabase::RefreshReport OvCore::AssetSystem::AssetDatabase::Refresh(const RefreshOptions& p_options)
{
	using Clock = std::chrono::steady_clock;

	const auto start = Clock::now();

	RefreshReport report;

	if (m_projectRoot.empty() || !std::filesystem::exists(m_projectRoot))
	{
		report.error = "Project assets folder does not exist.";
		return report;
	}

	/* Snapshot of the previous state, used to detect changes and avoid rescanning untouched assets */
	std::unordered_map<std::string, AssetMetadata> previous;
	previous.reserve(m_assets.size());

	for (const auto& metadata : m_assets)
	{
		previous.emplace(MakeIndexKey(metadata.relativePath, metadata.origin), metadata);
	}

	std::vector<AssetMetadata> assets;
	std::vector<size_t> assetsToScan;
	std::unordered_map<uint64_t, std::string> usedGUIDs;

	ScanState state;
	state.report = &report;
	state.results = &assets;
	state.assetsToScan = &assetsToScan;
	state.usedGUIDs = &usedGUIDs;

	ScanOrigin(EAssetOrigin::PROJECT, p_options, previous, state);

	if (!m_engineRoot.empty() && std::filesystem::exists(m_engineRoot))
	{
		ScanOrigin(EAssetOrigin::ENGINE, p_options, previous, state);
	}

	m_assets = std::move(assets);
	RebuildIndexes();

	/* Dependencies must be resolved once every asset is known, so paths can be matched */
	ResolveDependencies(p_options, assetsToScan, report);

	/* Change detection */
	std::unordered_set<std::string> currentKeys;
	currentKeys.reserve(m_assets.size());

	for (const auto& metadata : m_assets)
	{
		const auto key = MakeIndexKey(metadata.relativePath, metadata.origin);
		currentKeys.insert(key);

		auto found = previous.find(key);

		if (found == previous.end())
		{
			report.added.push_back(metadata.GetResourcePath());
		}
		else if (!IsSameContent(found->second, metadata))
		{
			report.modified.push_back(metadata.GetResourcePath());
		}
	}

	for (const auto& [key, metadata] : previous)
	{
		if (!currentKeys.contains(key))
		{
			if (p_options.removeMissingAssets)
			{
				report.removed.push_back(metadata.GetResourcePath());
			}
			else
			{
				m_assets.push_back(metadata);
			}
		}
	}

	RebuildIndexes();

	report.assetCount = m_assets.size();
	report.durationMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
	report.succeeded = true;

	SaveCache();

	/* Notify listeners only once the database is in a consistent state */
	for (const auto& addedPath : report.added)
	{
		if (const auto* metadata = GetMetadataByResourcePath(addedPath))
		{
			AssetImportedEvent.Invoke(*metadata);
		}
	}

	for (const auto& modifiedPath : report.modified)
	{
		if (const auto* metadata = GetMetadataByResourcePath(modifiedPath))
		{
			AssetModifiedEvent.Invoke(*metadata);
		}
	}

	for (const auto& removedPath : report.removed)
	{
		AssetRemovedEvent.Invoke(removedPath, IsEngineResourcePath(removedPath) ? EAssetOrigin::ENGINE : EAssetOrigin::PROJECT);
	}

	m_initialized = true;

	RefreshedEvent.Invoke(report);

	return report;
}

void OvCore::AssetSystem::AssetDatabase::ScanOrigin(
	EAssetOrigin p_origin,
	const RefreshOptions& p_options,
	const std::unordered_map<std::string, AssetMetadata>& p_previous,
	ScanState& p_state
)
{
	const auto& root = p_origin == EAssetOrigin::ENGINE ? m_engineRoot : m_projectRoot;

	if (root.empty() || !std::filesystem::exists(root))
	{
		return;
	}

	std::error_code error;

	for (auto iterator = std::filesystem::recursive_directory_iterator(root, std::filesystem::directory_options::skip_permission_denied, error);
		iterator != std::filesystem::recursive_directory_iterator();
		iterator.increment(error))
	{
		if (error)
		{
			p_state.report->warnings.push_back("Failed to browse \"" + iterator->path().string() + "\": " + error.message());
			error.clear();
			continue;
		}

		const auto& entry = *iterator;

		if (entry.is_directory(error))
		{
			if (IsHiddenEntry(entry.path()))
			{
				iterator.disable_recursion_pending();
			}

			continue;
		}

		if (!entry.is_regular_file(error) || IsHiddenEntry(entry.path()))
		{
			continue;
		}

		const auto extension = entry.path().extension().string();

		if (extension == kMetaExtension)
		{
			continue;
		}

		const auto type = GetAssetTypeFromExtension(extension);

		if (type == EAssetType::UNKNOWN)
		{
			continue;
		}

		AssetMetadata metadata;
		metadata.relativePath = GetRelativePath(root, entry.path());
		metadata.origin = p_origin;
		metadata.type = type;

		uint64_t guid = 0;

		if (!ReadOrCreateMetadata(entry.path(), metadata.relativePath, p_origin, p_options.generateMissingMetadata, *p_state.report, guid))
		{
			continue;
		}

		if (p_state.usedGUIDs->contains(guid) && (*p_state.usedGUIDs)[guid] != entry.path().string())
		{
			const auto conflictingPath = (*p_state.usedGUIDs)[guid];
			const auto duplicatedGUID = guid;

			guid = GenerateUniqueGUID();
			m_duplicateGUIDs.push_back(
				"\"" + entry.path().string() + "\" and \"" + conflictingPath + "\" shared GUID " +
				std::to_string(duplicatedGUID) + ", a new GUID was assigned"
			);

			p_state.report->warnings.push_back(m_duplicateGUIDs.back());

			metadata.guid = guid;
			WriteMetadata(entry.path(), metadata);
		}

		(*p_state.usedGUIDs)[guid] = entry.path().string();

		metadata.guid = guid;
		metadata.size = static_cast<uint64_t>(std::filesystem::file_size(entry.path(), error));
		metadata.lastWriteTime = GetFileTimestamp(entry.path());

		const auto key = MakeIndexKey(metadata.relativePath, metadata.origin);
		const auto found = p_previous.find(key);

		const bool canReusePreviousMetadata =
			found != p_previous.end() &&
			found->second.size == metadata.size &&
			found->second.lastWriteTime == metadata.lastWriteTime &&
			found->second.contentHash != 0;

		if (canReusePreviousMetadata)
		{
			metadata.contentHash = found->second.contentHash;
			metadata.dependencies = found->second.dependencies;
			metadata.unresolvedGUIDs = found->second.unresolvedGUIDs;
			metadata.unresolvedReferences = found->second.unresolvedReferences;
		}
		else
		{
			metadata.contentHash = ComputeFileHash(entry.path());
			p_state.assetsToScan->push_back(p_state.results->size());
		}

		p_state.results->push_back(std::move(metadata));
	}
}

bool OvCore::AssetSystem::AssetDatabase::ReadOrCreateMetadata(
	const std::filesystem::path& p_absolutePath,
	const std::string& p_relativePath,
	EAssetOrigin p_origin,
	bool p_generateMetadata,
	RefreshReport& p_report,
	uint64_t& p_guid
)
{
	p_guid = 0;

	const auto metadataPath = GetMetadataPathFor(p_absolutePath);

	if (std::filesystem::exists(metadataPath))
	{
		tinyxml2::XMLDocument document;

		if (document.LoadFile(metadataPath.string().c_str()) == tinyxml2::XML_SUCCESS)
		{
			const auto* root = document.FirstChildElement(std::string{ kMetaRootElement }.c_str());

			if (root)
			{
				Helpers::XmlUtils::ReadUInt64(*root, "guid", p_guid);

				uint32_t version = 0;
				root->QueryUnsignedAttribute("version", &version);

				if (p_guid != 0 && version == AssetMetadata::kImporterVersion)
				{
					return true;
				}

				if (p_guid != 0)
				{
					/* The metadata is outdated: keep the identity, refresh the content */
					AssetMetadata metadata;
					metadata.guid = p_guid;
					metadata.relativePath = p_relativePath;
					metadata.origin = p_origin;
					metadata.type = GetAssetTypeFromExtension(p_absolutePath.extension().string());
					WriteMetadata(p_absolutePath, metadata);
					return true;
				}
			}
		}

		if (p_guid == 0)
		{
			p_report.warnings.push_back("Corrupted metadata file \"" + metadataPath.string() + "\", a new identity will be generated.");
		}
	}

	if (!p_generateMetadata)
	{
		p_report.warnings.push_back("Missing metadata file for \"" + p_absolutePath.string() + "\".");
		return false;
	}

	AssetMetadata metadata;
	metadata.guid = GenerateUniqueGUID();
	metadata.relativePath = p_relativePath;
	metadata.origin = p_origin;
	metadata.type = GetAssetTypeFromExtension(p_absolutePath.extension().string());

	WriteMetadata(p_absolutePath, metadata);

	p_guid = metadata.guid;
	return true;
}

void OvCore::AssetSystem::AssetDatabase::WriteMetadata(const std::filesystem::path& p_absolutePath, const AssetMetadata& p_metadata) const
{
	tinyxml2::XMLDocument document;

	auto* declaration = document.NewDeclaration();
	document.InsertFirstChild(declaration);

	auto* root = document.NewElement(std::string{ kMetaRootElement }.c_str());
	document.InsertEndChild(root);

	p_metadata.Serialize(document, *root);

	const auto metadataPath = GetMetadataPathFor(p_absolutePath);

	std::error_code error;
	std::filesystem::create_directories(metadataPath.parent_path(), error);

	if (document.SaveFile(metadataPath.string().c_str()) != tinyxml2::XML_SUCCESS)
	{
		OVLOG_ERROR("Failed to write asset metadata \"" + metadataPath.string() + "\".");
	}
}

void OvCore::AssetSystem::AssetDatabase::ResolveDependencies(
	const RefreshOptions& p_options,
	const std::vector<size_t>& p_assetsToScan,
	RefreshReport& p_report
)
{
	static_cast<void>(p_report);

	if (!p_options.scanDependencies)
	{
		return;
	}

	for (size_t index : p_assetsToScan)
	{
		if (index >= m_assets.size())
		{
			continue;
		}

		auto& metadata = m_assets[index];
		const auto absolutePath = metadata.GetAbsolutePath(m_projectRoot, m_engineRoot);
		const auto scanned = AssetDependencyScanner::Scan(absolutePath, metadata.type);

		std::vector<uint64_t> dependencies;
		std::vector<uint64_t> unresolvedGUIDs;
		std::vector<std::string> unresolvedReferences;

		for (uint64_t guid : scanned.guids)
		{
			if (guid == metadata.guid)
			{
				continue;
			}

			if (m_guidToIndex.contains(guid))
			{
				dependencies.push_back(guid);
			}
			else
			{
				unresolvedGUIDs.push_back(guid);
			}
		}

		for (const auto& resourcePath : scanned.resourcePaths)
		{
			const auto guid = ResolveResourcePath(resourcePath);

			if (!guid.has_value())
			{
				unresolvedReferences.push_back(resourcePath);
			}
			else if (guid.value() != metadata.guid)
			{
				dependencies.push_back(guid.value());
			}
		}

		std::sort(dependencies.begin(), dependencies.end());
		dependencies.erase(std::unique(dependencies.begin(), dependencies.end()), dependencies.end());
		std::sort(unresolvedGUIDs.begin(), unresolvedGUIDs.end());
		unresolvedGUIDs.erase(std::unique(unresolvedGUIDs.begin(), unresolvedGUIDs.end()), unresolvedGUIDs.end());
		std::sort(unresolvedReferences.begin(), unresolvedReferences.end());
		unresolvedReferences.erase(std::unique(unresolvedReferences.begin(), unresolvedReferences.end()), unresolvedReferences.end());

		metadata.dependencies = std::move(dependencies);
		metadata.unresolvedGUIDs = std::move(unresolvedGUIDs);
		metadata.unresolvedReferences = std::move(unresolvedReferences);
	}
}

void OvCore::AssetSystem::AssetDatabase::RebuildIndexes()
{
	m_guidToIndex.clear();
	m_pathToIndex.clear();
	m_reverseDependencies.clear();

	m_guidToIndex.reserve(m_assets.size());
	m_pathToIndex.reserve(m_assets.size());

	for (size_t index = 0; index < m_assets.size(); ++index)
	{
		const auto& metadata = m_assets[index];

		m_guidToIndex[metadata.guid] = index;
		m_pathToIndex[MakeIndexKey(metadata.relativePath, metadata.origin)] = index;
	}

	for (const auto& metadata : m_assets)
	{
		for (uint64_t dependency : metadata.dependencies)
		{
			auto& dependents = m_reverseDependencies[dependency];

			if (std::find(dependents.begin(), dependents.end(), metadata.guid) == dependents.end())
			{
				dependents.push_back(metadata.guid);
			}
		}
	}
}

std::optional<uint64_t> OvCore::AssetSystem::AssetDatabase::ResolveResourcePath(const std::string& p_resourcePath) const
{
	const std::string normalized = NormalizeRelativePath(p_resourcePath);

	if (normalized.empty())
	{
		return std::nullopt;
	}

	if (IsEngineResourcePath(normalized))
	{
		const auto found = m_pathToIndex.find(MakeIndexKey(normalized.substr(1), EAssetOrigin::ENGINE));
		return found != m_pathToIndex.end() ? std::make_optional(m_assets[found->second].guid) : std::nullopt;
	}

	if (const auto found = m_pathToIndex.find(MakeIndexKey(normalized, EAssetOrigin::PROJECT)); found != m_pathToIndex.end())
	{
		return m_assets[found->second].guid;
	}

	if (const auto found = m_pathToIndex.find(MakeIndexKey(normalized, EAssetOrigin::ENGINE)); found != m_pathToIndex.end())
	{
		return m_assets[found->second].guid;
	}

	return std::nullopt;
}

uint64_t OvCore::AssetSystem::AssetDatabase::GenerateUniqueGUID() const
{
	uint64_t guid = 0;

	do
	{
		guid = OvTools::Utils::GenerateGUID();
	} while (guid == 0 || m_guidToIndex.contains(guid));

	return guid;
}

std::string OvCore::AssetSystem::AssetDatabase::MakeIndexKey(const std::string& p_relativePath, EAssetOrigin p_origin)
{
	return (p_origin == EAssetOrigin::ENGINE ? ":" : "") + NormalizeRelativePath(p_relativePath);
}

bool OvCore::AssetSystem::AssetDatabase::ImportAsset(const std::string& p_relativePath, EAssetOrigin p_origin)
{
	const auto absolutePath = GetAbsolutePath(NormalizeRelativePath(p_relativePath), p_origin);

	if (!std::filesystem::exists(absolutePath))
	{
		OVLOG_ERROR("Failed to import asset \"" + absolutePath.string() + "\": file does not exist.");
		return false;
	}

	const auto type = GetAssetTypeFromExtension(absolutePath.extension().string());

	if (type == EAssetType::UNKNOWN)
	{
		OVLOG_ERROR("Failed to import asset \"" + absolutePath.string() + "\": unsupported asset extension.");
		return false;
	}

	RefreshReport report;
	const auto normalizedPath = GetRelativePath(
		p_origin == EAssetOrigin::ENGINE ? m_engineRoot : m_projectRoot,
		absolutePath
	);

	uint64_t guid = 0;

	if (!ReadOrCreateMetadata(absolutePath, normalizedPath, p_origin, true, report, guid))
	{
		return false;
	}

	const auto key = MakeIndexKey(normalizedPath, p_origin);
	const bool existed = m_pathToIndex.contains(key);

	AssetMetadata metadata;
	metadata.guid = guid;
	metadata.relativePath = normalizedPath;
	metadata.origin = p_origin;
	metadata.type = type;
	metadata.size = static_cast<uint64_t>(std::filesystem::file_size(absolutePath));
	metadata.lastWriteTime = GetFileTimestamp(absolutePath);
	metadata.contentHash = ComputeFileHash(absolutePath);

	const auto scanned = AssetDependencyScanner::Scan(absolutePath, type);

	for (uint64_t dependencyGUID : scanned.guids)
	{
		if (dependencyGUID != guid && m_guidToIndex.contains(dependencyGUID))
		{
			metadata.dependencies.push_back(dependencyGUID);
		}
		else if (dependencyGUID != guid)
		{
			metadata.unresolvedGUIDs.push_back(dependencyGUID);
		}
	}

	for (const auto& resourcePath : scanned.resourcePaths)
	{
		const auto resolved = ResolveResourcePath(resourcePath);

		if (resolved.has_value() && resolved.value() != guid)
		{
			metadata.dependencies.push_back(resolved.value());
		}
		else if (!resolved.has_value())
		{
			metadata.unresolvedReferences.push_back(resourcePath);
		}
	}

	std::sort(metadata.dependencies.begin(), metadata.dependencies.end());
	metadata.dependencies.erase(std::unique(metadata.dependencies.begin(), metadata.dependencies.end()), metadata.dependencies.end());

	if (existed)
	{
		const auto index = m_pathToIndex.at(key);
		m_assets[index] = metadata;
	}
	else
	{
		m_assets.push_back(metadata);
	}

	RebuildIndexes();
	SaveCache();

	if (existed)
	{
		AssetModifiedEvent.Invoke(*GetMetadata(guid));
	}
	else
	{
		AssetImportedEvent.Invoke(*GetMetadata(guid));
	}

	return true;
}

bool OvCore::AssetSystem::AssetDatabase::MoveAsset(uint64_t p_guid, const std::string& p_newRelativePath)
{
	const auto index = m_guidToIndex.find(p_guid);

	if (index == m_guidToIndex.end())
	{
		return false;
	}

	auto& metadata = m_assets[index->second];

	if (metadata.origin != EAssetOrigin::PROJECT)
	{
		OVLOG_ERROR("Engine assets cannot be moved (Attempted to move \"" + metadata.GetResourcePath() + "\").");
		return false;
	}

	const auto fromPath = metadata.GetAbsolutePath(m_projectRoot, m_engineRoot);
	const auto toRelativePath = NormalizeRelativePath(p_newRelativePath);
	const auto toPath = GetAbsolutePath(toRelativePath, EAssetOrigin::PROJECT);

	if (!std::filesystem::exists(fromPath))
	{
		OVLOG_ERROR("Failed to move asset \"" + metadata.GetResourcePath() + "\": source file does not exist.");
		return false;
	}

	std::error_code error;
	std::filesystem::create_directories(toPath.parent_path(), error);

	std::filesystem::rename(fromPath, toPath, error);

	if (error)
	{
		std::filesystem::copy_file(fromPath, toPath, std::filesystem::copy_options::overwrite_existing, error);

		if (error)
		{
			OVLOG_ERROR("Failed to move asset \"" + metadata.GetResourcePath() + "\": " + error.message());
			return false;
		}

		std::filesystem::remove(fromPath, error);
	}

	const auto fromMetadataPath = GetMetadataPathFor(fromPath);
	const auto toMetadataPath = GetMetadataPathFor(toPath);

	if (std::filesystem::exists(fromMetadataPath))
	{
		std::filesystem::rename(fromMetadataPath, toMetadataPath, error);
	}

	const auto previousResourcePath = metadata.GetResourcePath();

	metadata.relativePath = toRelativePath;
	metadata.type = GetAssetTypeFromExtension(toPath.extension().string());
	WriteMetadata(toPath, metadata);

	RebuildIndexes();
	SaveCache();

	OVLOG_INFO("Moved asset \"" + previousResourcePath + "\" to \"" + metadata.GetResourcePath() + "\" (GUID preserved).");

	AssetModifiedEvent.Invoke(metadata);

	return true;
}

bool OvCore::AssetSystem::AssetDatabase::DeleteAsset(uint64_t p_guid, bool p_deleteFile)
{
	const auto index = m_guidToIndex.find(p_guid);

	if (index == m_guidToIndex.end())
	{
		return false;
	}

	const AssetMetadata metadata = m_assets[index->second];
	const auto absolutePath = metadata.GetAbsolutePath(m_projectRoot, m_engineRoot);

	std::error_code error;
	std::filesystem::remove(GetMetadataPathFor(absolutePath), error);

	if (p_deleteFile)
	{
		std::filesystem::remove(absolutePath, error);

		if (error)
		{
			OVLOG_ERROR("Failed to delete asset \"" + metadata.GetResourcePath() + "\": " + error.message());
			return false;
		}
	}

	m_assets.erase(m_assets.begin() + static_cast<std::ptrdiff_t>(index->second));

	RebuildIndexes();
	SaveCache();

	AssetRemovedEvent.Invoke(metadata.GetResourcePath(), metadata.origin);

	return true;
}

bool OvCore::AssetSystem::AssetDatabase::SaveCache() const
{
	const auto databasePath = GetDatabasePath();

	std::error_code error;
	std::filesystem::create_directories(databasePath.parent_path(), error);

	tinyxml2::XMLDocument document;

	auto* root = document.NewElement(std::string{ kDatabaseRootElement }.c_str());
	root->SetAttribute("version", static_cast<uint32_t>(kDatabaseVersion));
	document.InsertEndChild(root);

	for (const auto& metadata : m_assets)
	{
		auto* assetNode = document.NewElement("asset");
		Helpers::XmlUtils::WriteUInt64(*assetNode, "guid", metadata.guid);
		assetNode->SetAttribute("path", metadata.relativePath.c_str());
		assetNode->SetAttribute("origin", std::string{ GetAssetOriginName(metadata.origin) }.c_str());
		assetNode->SetAttribute("type", std::string{ GetAssetTypeName(metadata.type) }.c_str());
		Helpers::XmlUtils::WriteUInt64(*assetNode, "size", metadata.size);
		Helpers::XmlUtils::WriteUInt64(*assetNode, "mtime", metadata.lastWriteTime);
		Helpers::XmlUtils::WriteUInt64(*assetNode, "hash", metadata.contentHash);

		if (!metadata.dependencies.empty())
		{
			auto* dependenciesNode = document.NewElement("dependencies");
			assetNode->InsertEndChild(dependenciesNode);

			for (uint64_t dependency : metadata.dependencies)
			{
				auto* dependencyNode = document.NewElement("dependency");
				Helpers::XmlUtils::WriteUInt64(*dependencyNode, "guid", dependency);
				dependenciesNode->InsertEndChild(dependencyNode);
			}
		}

		for (uint64_t unresolvedGUID : metadata.unresolvedGUIDs)
		{
			auto* guidNode = document.NewElement("unresolved_guid");
			Helpers::XmlUtils::WriteUInt64(*guidNode, "value", unresolvedGUID);
			assetNode->InsertEndChild(guidNode);
		}

		for (const auto& reference : metadata.unresolvedReferences)
		{
			auto* referenceNode = document.NewElement("unresolved_reference");
			referenceNode->SetAttribute("path", reference.c_str());
			assetNode->InsertEndChild(referenceNode);
		}

		root->InsertEndChild(assetNode);
	}

	return document.SaveFile(databasePath.string().c_str()) == tinyxml2::XML_SUCCESS;
}

bool OvCore::AssetSystem::AssetDatabase::LoadCache()
{
	const auto databasePath = GetDatabasePath();

	if (!std::filesystem::exists(databasePath))
	{
		return false;
	}

	tinyxml2::XMLDocument document;

	if (document.LoadFile(databasePath.string().c_str()) != tinyxml2::XML_SUCCESS)
	{
		OVLOG_WARNING("Failed to read asset database cache \"" + databasePath.string() + "\", falling back to a full scan.");
		return false;
	}

	const auto* root = document.FirstChildElement(std::string{ kDatabaseRootElement }.c_str());

	if (!root)
	{
		return false;
	}

	uint32_t version = 0;
	root->QueryUnsignedAttribute("version", &version);

	if (version != kDatabaseVersion)
	{
		return false;
	}

	m_assets.clear();

	for (const auto* assetNode = root->FirstChildElement("asset"); assetNode; assetNode = assetNode->NextSiblingElement("asset"))
	{
		AssetMetadata metadata;

		Helpers::XmlUtils::ReadUInt64(*assetNode, "guid", metadata.guid);

		if (const char* path = assetNode->Attribute("path"))
		{
			metadata.relativePath = NormalizeRelativePath(path);
		}

		if (const char* origin = assetNode->Attribute("origin"))
		{
			metadata.origin = GetAssetOriginFromName(origin);
		}

		if (const char* type = assetNode->Attribute("type"))
		{
			metadata.type = GetAssetTypeFromName(type);
		}

		Helpers::XmlUtils::ReadUInt64(*assetNode, "size", metadata.size);
		Helpers::XmlUtils::ReadUInt64(*assetNode, "mtime", metadata.lastWriteTime);
		Helpers::XmlUtils::ReadUInt64(*assetNode, "hash", metadata.contentHash);

		if (const auto* dependenciesNode = assetNode->FirstChildElement("dependencies"))
		{
			for (const auto* dependencyNode = dependenciesNode->FirstChildElement("dependency");
				dependencyNode;
				dependencyNode = dependencyNode->NextSiblingElement("dependency"))
			{
				uint64_t dependency = 0;

				if (Helpers::XmlUtils::ReadUInt64(*dependencyNode, "guid", dependency))
				{
					metadata.dependencies.push_back(dependency);
				}
			}
		}

		for (const auto* guidNode = assetNode->FirstChildElement("unresolved_guid"); guidNode; guidNode = guidNode->NextSiblingElement("unresolved_guid"))
		{
			uint64_t unresolvedGUID = 0;

			if (Helpers::XmlUtils::ReadUInt64(*guidNode, "value", unresolvedGUID) && unresolvedGUID != 0)
			{
				metadata.unresolvedGUIDs.push_back(unresolvedGUID);
			}
		}

		for (const auto* referenceNode = assetNode->FirstChildElement("unresolved_reference"); referenceNode; referenceNode = referenceNode->NextSiblingElement("unresolved_reference"))
		{
			if (const char* referencePath = referenceNode->Attribute("path"))
			{
				metadata.unresolvedReferences.emplace_back(referencePath);
			}
		}

		if (metadata.guid != 0 && !metadata.relativePath.empty())
		{
			m_assets.push_back(std::move(metadata));
		}
	}

	RebuildIndexes();

	return !m_assets.empty();
}

const OvCore::AssetSystem::AssetMetadata* OvCore::AssetSystem::AssetDatabase::GetMetadata(uint64_t p_guid) const
{
	const auto found = m_guidToIndex.find(p_guid);
	return found != m_guidToIndex.end() ? &m_assets[found->second] : nullptr;
}

const OvCore::AssetSystem::AssetMetadata* OvCore::AssetSystem::AssetDatabase::GetMetadata(const std::string& p_relativePath, EAssetOrigin p_origin) const
{
	const auto found = m_pathToIndex.find(MakeIndexKey(p_relativePath, p_origin));
	return found != m_pathToIndex.end() ? &m_assets[found->second] : nullptr;
}

const OvCore::AssetSystem::AssetMetadata* OvCore::AssetSystem::AssetDatabase::GetMetadataByResourcePath(const std::string& p_resourcePath) const
{
	if (IsEngineResourcePath(p_resourcePath))
	{
		return GetMetadata(p_resourcePath.substr(1), EAssetOrigin::ENGINE);
	}

	if (const auto* metadata = GetMetadata(p_resourcePath, EAssetOrigin::PROJECT))
	{
		return metadata;
	}

	return GetMetadata(p_resourcePath, EAssetOrigin::ENGINE);
}

uint64_t OvCore::AssetSystem::AssetDatabase::GetGUID(const std::string& p_resourcePath) const
{
	const auto* metadata = GetMetadataByResourcePath(p_resourcePath);
	return metadata ? metadata->guid : 0;
}

std::optional<std::string> OvCore::AssetSystem::AssetDatabase::GetResourcePath(uint64_t p_guid) const
{
	const auto* metadata = GetMetadata(p_guid);
	return metadata ? std::make_optional(metadata->GetResourcePath()) : std::nullopt;
}

std::filesystem::path OvCore::AssetSystem::AssetDatabase::GetAbsolutePath(uint64_t p_guid) const
{
	const auto* metadata = GetMetadata(p_guid);
	return metadata ? metadata->GetAbsolutePath(m_projectRoot, m_engineRoot) : std::filesystem::path{};
}

const std::vector<OvCore::AssetSystem::AssetMetadata>& OvCore::AssetSystem::AssetDatabase::GetAssets() const
{
	return m_assets;
}

std::vector<const OvCore::AssetSystem::AssetMetadata*> OvCore::AssetSystem::AssetDatabase::GetAssetsOfType(EAssetType p_type) const
{
	std::vector<const AssetMetadata*> result;

	for (const auto& metadata : m_assets)
	{
		if (metadata.type == p_type)
		{
			result.push_back(&metadata);
		}
	}

	return result;
}

std::vector<uint64_t> OvCore::AssetSystem::AssetDatabase::GetDependencies(uint64_t p_guid) const
{
	const auto* metadata = GetMetadata(p_guid);
	return metadata ? metadata->dependencies : std::vector<uint64_t>{};
}

std::vector<uint64_t> OvCore::AssetSystem::AssetDatabase::GetDependents(uint64_t p_guid) const
{
	const auto found = m_reverseDependencies.find(p_guid);
	return found != m_reverseDependencies.end() ? found->second : std::vector<uint64_t>{};
}

std::vector<uint64_t> OvCore::AssetSystem::AssetDatabase::GetDependencyClosure(uint64_t p_guid, bool p_includeRoot) const
{
	std::vector<uint64_t> closure;
	std::unordered_set<uint64_t> visited;
	std::vector<uint64_t> pending{ p_guid };

	while (!pending.empty())
	{
		const uint64_t current = pending.back();
		pending.pop_back();

		if (!visited.insert(current).second)
		{
			continue;
		}

		if (current != p_guid || p_includeRoot)
		{
			closure.push_back(current);
		}

		for (uint64_t dependency : GetDependencies(current))
		{
			if (!visited.contains(dependency))
			{
				pending.push_back(dependency);
			}
		}
	}

	return closure;
}

bool OvCore::AssetSystem::AssetDatabase::DependsOn(uint64_t p_asset, uint64_t p_potentialDependency) const
{
	if (p_asset == p_potentialDependency)
	{
		return false;
	}

	const auto closure = GetDependencyClosure(p_asset);
	return std::find(closure.begin(), closure.end(), p_potentialDependency) != closure.end();
}

const std::filesystem::path& OvCore::AssetSystem::AssetDatabase::GetProjectRoot() const
{
	return m_projectRoot;
}

const std::filesystem::path& OvCore::AssetSystem::AssetDatabase::GetEngineRoot() const
{
	return m_engineRoot;
}

std::filesystem::path OvCore::AssetSystem::AssetDatabase::GetMetadataPath(uint64_t p_guid) const
{
	const auto* metadata = GetMetadata(p_guid);

	return metadata ? GetMetadataPathFor(metadata->GetAbsolutePath(m_projectRoot, m_engineRoot)) : std::filesystem::path{};
}

std::filesystem::path OvCore::AssetSystem::AssetDatabase::GetDatabasePath() const
{
	return m_projectRoot / std::string{ kDatabaseFileName };
}

std::filesystem::path OvCore::AssetSystem::AssetDatabase::GetAbsolutePath(
	const std::string& p_relativePath,
	EAssetOrigin p_origin
) const
{
	const auto& root = p_origin == EAssetOrigin::ENGINE ? m_engineRoot : m_projectRoot;
	return (root / std::filesystem::path{ NormalizeRelativePath(p_relativePath) }).lexically_normal();
}

OvCore::AssetSystem::AssetDatabase::ValidationReport OvCore::AssetSystem::AssetDatabase::Validate() const
{
	ValidationReport report;

	report.duplicateGUIDs = m_duplicateGUIDs;

	for (const auto& metadata : m_assets)
	{
		for (uint64_t dependency : metadata.dependencies)
		{
			if (!m_guidToIndex.contains(dependency))
			{
				report.missingReferences.push_back(MissingReference{
					metadata.guid,
					metadata.GetResourcePath(),
					dependency,
					{}
				});
			}
		}

		for (uint64_t unresolvedGUID : metadata.unresolvedGUIDs)
		{
			report.missingReferences.push_back(MissingReference{
				metadata.guid,
				metadata.GetResourcePath(),
				unresolvedGUID,
				{}
			});
		}

		for (const auto& reference : metadata.unresolvedReferences)
		{
			report.unresolvedPaths.push_back("\"" + metadata.GetResourcePath() + "\" references missing path \"" + reference + "\"");
		}
	}

	/* Orphan metadata files: a .meta file without its asset */
	for (const auto& root : { m_projectRoot, m_engineRoot })
	{
		if (root.empty() || !std::filesystem::exists(root))
		{
			continue;
		}

		std::error_code error;

		for (auto iterator = std::filesystem::recursive_directory_iterator(root, std::filesystem::directory_options::skip_permission_denied, error);
			iterator != std::filesystem::recursive_directory_iterator();
			iterator.increment(error))
		{
			if (error)
			{
				error.clear();
				continue;
			}

			if (iterator->is_directory(error))
			{
				if (IsHiddenEntry(iterator->path()))
				{
					iterator.disable_recursion_pending();
				}

				continue;
			}

			if (iterator->path().extension() != kMetaExtension)
			{
				continue;
			}

			const auto assetPath = std::filesystem::path{ iterator->path().string().substr(0, iterator->path().string().size() - kMetaExtension.size()) };

			if (!std::filesystem::exists(assetPath))
			{
				report.orphanMetadata.push_back(iterator->path().string());
			}
		}
	}

	/* Cycle detection (Iterative depth first search with three states) */
	std::unordered_map<uint64_t, uint8_t> states;

	for (const auto& metadata : m_assets)
	{
		if (states[metadata.guid] != 0)
		{
			continue;
		}

		std::vector<uint64_t> stack{ metadata.guid };
		std::vector<size_t> indexes{ 0 };
		states[metadata.guid] = 1;

		while (!stack.empty())
		{
			const uint64_t current = stack.back();
			const auto* currentMetadata = GetMetadata(current);
			const auto& dependencies = currentMetadata ? currentMetadata->dependencies : std::vector<uint64_t>{};

			if (indexes.back() >= dependencies.size())
			{
				states[current] = 2;
				stack.pop_back();
				indexes.pop_back();
				continue;
			}

			const uint64_t dependency = dependencies[indexes.back()++];

			if (!m_guidToIndex.contains(dependency))
			{
				continue;
			}

			if (states[dependency] == 1)
			{
				const auto* owner = GetMetadata(current);
				const auto* target = GetMetadata(dependency);
				report.cycles.push_back(
					"\"" + (owner ? owner->GetResourcePath() : std::to_string(current)) + "\" <-> \"" +
					(target ? target->GetResourcePath() : std::to_string(dependency)) + "\""
				);

				continue;
			}

			if (states[dependency] == 0)
			{
				states[dependency] = 1;
				stack.push_back(dependency);
				indexes.push_back(0);
			}
		}
	}

	return report;
}
