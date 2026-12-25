/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <string_view>
#include <unordered_set>

#include <tinyxml2.h>

#include <OvCore/AssetSystem/AssetDependencyScanner.h>
#include <OvCore/AssetSystem/AssetMetadata.h>

namespace
{
	using namespace OvCore::AssetSystem;

	constexpr std::string_view kGUIDAttributeName = "guid";
	constexpr size_t kMaxResourcePathLength = 512;

	std::string Trim(const std::string& p_value)
	{
		const auto first = p_value.find_first_not_of(" \t\r\n");

		if (first == std::string::npos)
		{
			return {};
		}

		const auto last = p_value.find_last_not_of(" \t\r\n");
		return p_value.substr(first, last - first + 1);
	}

	bool TryParseGUID(const std::string& p_value, uint64_t& p_guid)
	{
		const std::string trimmed = Trim(p_value);

		if (trimmed.empty())
		{
			return false;
		}

		const auto* begin = trimmed.data();
		const auto* end = begin + trimmed.size();
		const auto result = std::from_chars(begin, end, p_guid);

		return result.ec == std::errc{} && result.ptr == end && p_guid != 0;
	}

	void AddGUID(ScannedReferences& p_references, std::unordered_set<uint64_t>& p_seenGUIDs, uint64_t p_guid)
	{
		if (p_guid != 0 && p_seenGUIDs.insert(p_guid).second)
		{
			p_references.guids.push_back(p_guid);
		}
	}

	void ConsiderValue(
		const std::string& p_value,
		ScannedReferences& p_references,
		std::unordered_set<std::string>& p_seenPaths)
	{
		std::string resourcePath;

		if (AssetDependencyScanner::TryExtractResourcePath(p_value, resourcePath))
		{
			if (p_seenPaths.insert(resourcePath).second)
			{
				p_references.resourcePaths.push_back(resourcePath);
			}
		}
	}

	void ScanXmlElement(
		const tinyxml2::XMLElement& p_element,
		ScannedReferences& p_references,
		std::unordered_set<uint64_t>& p_seenGUIDs,
		std::unordered_set<std::string>& p_seenPaths)
	{
		for (const auto* attribute = p_element.FirstAttribute(); attribute; attribute = attribute->Next())
		{
			const std::string value = attribute->Value();

			if (AssetDependencyScanner::IsGUIDAttribute(attribute->Name()))
			{
				uint64_t guid = 0;

				if (TryParseGUID(value, guid))
				{
					AddGUID(p_references, p_seenGUIDs, guid);
				}
			}
			else
			{
				ConsiderValue(value, p_references, p_seenPaths);
			}
		}

		if (const char* text = p_element.GetText())
		{
			const std::string value = Trim(text);

			uint64_t guid = 0;

			if (AssetDependencyScanner::IsGUIDAttribute(p_element.Name()) && TryParseGUID(value, guid))
			{
				AddGUID(p_references, p_seenGUIDs, guid);
			}
			else
			{
				ConsiderValue(value, p_references, p_seenPaths);
			}
		}

		for (const auto* child = p_element.FirstChildElement(); child; child = child->NextSiblingElement())
		{
			ScanXmlElement(*child, p_references, p_seenGUIDs, p_seenPaths);
		}
	}

	void ScanXml(
		const std::filesystem::path& p_path,
		ScannedReferences& p_references,
		std::unordered_set<uint64_t>& p_seenGUIDs,
		std::unordered_set<std::string>& p_seenPaths)
	{
		tinyxml2::XMLDocument document;

		if (document.LoadFile(p_path.string().c_str()) != tinyxml2::XML_SUCCESS)
		{
			return;
		}

		if (const auto* root = document.RootElement())
		{
			ScanXmlElement(*root, p_references, p_seenGUIDs, p_seenPaths);
			p_references.scanned = true;
		}
	}

	void ScanQuotedStrings(
		const std::filesystem::path& p_path,
		ScannedReferences& p_references,
		std::unordered_set<std::string>& p_seenPaths)
	{
		std::ifstream stream(p_path, std::ios::binary);

		if (!stream)
		{
			return;
		}

		std::string content(AssetDependencyScanner::kMaxScanSize, '\0');
		stream.read(content.data(), static_cast<std::streamsize>(content.size()));
		content.resize(static_cast<size_t>(stream.gcount()));

		p_references.scanned = true;

		// Quoted strings (scripts) and XML text nodes (fallback parsing) both end up here
		for (size_t index = 0; index < content.size(); ++index)
		{
			const char character = content[index];

			if (character != '"' && character != '\'')
			{
				continue;
			}

			const auto closing = content.find(character, index + 1);

			if (closing == std::string::npos)
			{
				break;
			}

			const std::string value = Trim(content.substr(index + 1, closing - index - 1));

			if (!value.empty() && value.size() <= kMaxResourcePathLength)
			{
				ConsiderValue(value, p_references, p_seenPaths);
			}

			index = closing;
		}
	}
}

OvCore::AssetSystem::ScannedReferences OvCore::AssetSystem::AssetDependencyScanner::Scan(
	const std::filesystem::path& p_absolutePath,
	EAssetType p_type
)
{
	ScannedReferences references;

	if (!IsTextAssetType(p_type) || !std::filesystem::exists(p_absolutePath))
	{
		return references;
	}

	std::error_code error;
	const auto size = std::filesystem::file_size(p_absolutePath, error);

	if (!error && size > AssetDependencyScanner::kMaxScanSize)
	{
		return references;
	}

	std::unordered_set<uint64_t> seenGUIDs;
	std::unordered_set<std::string> seenPaths;

	const bool isXmlAsset = p_type != EAssetType::SCRIPT && p_type != EAssetType::SHADER && p_type != EAssetType::SHADER_PART;

	if (isXmlAsset)
	{
		ScanXml(p_absolutePath, references, seenGUIDs, seenPaths);
	}

	if (!references.scanned)
	{
		ScanQuotedStrings(p_absolutePath, references, seenPaths);
	}

	return references;
}

bool OvCore::AssetSystem::AssetDependencyScanner::TryExtractResourcePath(
	const std::string& p_value,
	std::string& p_normalizedPath
)
{
	std::string value = Trim(p_value);

	if (value.empty() || value.size() > kMaxResourcePathLength)
	{
		return false;
	}

	if (value.find_first_of("\r\n\t\"'<>") != std::string::npos)
	{
		return false;
	}

	std::replace(value.begin(), value.end(), '\\', '/');

	// Absolute paths are not resource paths
	if (value.starts_with('/'))
	{
		return false;
	}

	if (value.size() > 1 && value[1] == ':')
	{
		return false;
	}

	const auto extensionPosition = value.find_last_of('.');

	if (extensionPosition == std::string::npos)
	{
		return false;
	}

	const std::string_view extension = std::string_view{ value }.substr(extensionPosition);

	if (!IsKnownAssetExtension(extension))
	{
		return false;
	}

	p_normalizedPath = NormalizeRelativePath(value);
	return !p_normalizedPath.empty();
}

bool OvCore::AssetSystem::AssetDependencyScanner::IsGUIDAttribute(const char* p_attributeName)
{
	if (!p_attributeName)
	{
		return false;
	}

	const std::string_view name = p_attributeName;

	return name == kGUIDAttributeName || name.ends_with("_guid") || name.ends_with("Guid");
}
