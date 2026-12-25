/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cctype>
#include <fstream>

#include <tinyxml2.h>

#include <OvCore/AssetSystem/AssetMetadata.h>
#include <OvCore/Helpers/XmlUtils.h>

namespace
{
	constexpr size_t kHashReadBufferSize = 64 * 1024;

	std::string ToLower(std::string p_value)
	{
		std::transform(p_value.begin(), p_value.end(), p_value.begin(), [](unsigned char p_character)
		{
			return static_cast<char>(std::tolower(p_character));
		});

		return p_value;
	}
}

bool OvCore::AssetSystem::AssetMetadata::IsValid() const
{
	return guid != 0 && !relativePath.empty() && type != EAssetType::UNKNOWN;
}

std::string OvCore::AssetSystem::AssetMetadata::GetResourcePath() const
{
	return (origin == EAssetOrigin::ENGINE ? ":" : "") + relativePath;
}

std::filesystem::path OvCore::AssetSystem::AssetMetadata::GetAbsolutePath(
	const std::filesystem::path& p_projectRoot,
	const std::filesystem::path& p_engineRoot
) const
{
	const auto& root = origin == EAssetOrigin::ENGINE ? p_engineRoot : p_projectRoot;
	return (root / std::filesystem::path{ relativePath }).lexically_normal();
}

void OvCore::AssetSystem::AssetMetadata::Serialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_parent) const
{
	p_parent.SetAttribute("version", static_cast<uint32_t>(kImporterVersion));
	Helpers::XmlUtils::WriteUInt64(p_parent, "guid", guid);
	p_parent.SetAttribute("path", relativePath.c_str());
	p_parent.SetAttribute("origin", std::string{ GetAssetOriginName(origin) }.c_str());
	p_parent.SetAttribute("type", std::string{ GetAssetTypeName(type) }.c_str());

	if (!dependencies.empty())
	{
		auto* dependenciesNode = p_doc.NewElement("dependencies");
		p_parent.InsertEndChild(dependenciesNode);

		for (uint64_t dependency : dependencies)
		{
			auto* dependencyNode = p_doc.NewElement("dependency");
			Helpers::XmlUtils::WriteUInt64(*dependencyNode, "guid", dependency);
			dependenciesNode->InsertEndChild(dependencyNode);
		}
	}

	if (!unresolvedGUIDs.empty())
	{
		auto* guidsNode = p_doc.NewElement("unresolved_guids");
		p_parent.InsertEndChild(guidsNode);

		for (uint64_t unresolvedGUID : unresolvedGUIDs)
		{
			auto* guidNode = p_doc.NewElement("guid");
			Helpers::XmlUtils::WriteUInt64(*guidNode, "value", unresolvedGUID);
			guidsNode->InsertEndChild(guidNode);
		}
	}

	if (!unresolvedReferences.empty())
	{
		auto* referencesNode = p_doc.NewElement("unresolved_references");
		p_parent.InsertEndChild(referencesNode);

		for (const auto& reference : unresolvedReferences)
		{
			auto* referenceNode = p_doc.NewElement("reference");
			referenceNode->SetAttribute("path", reference.c_str());
			referencesNode->InsertEndChild(referenceNode);
		}
	}
}

bool OvCore::AssetSystem::AssetMetadata::Deserialize(const tinyxml2::XMLElement& p_element)
{
	Helpers::XmlUtils::ReadUInt64(p_element, "guid", guid);

	if (const char* attributePath = p_element.Attribute("path"))
	{
		relativePath = NormalizeRelativePath(attributePath);
	}

	if (const char* attributeOrigin = p_element.Attribute("origin"))
	{
		origin = GetAssetOriginFromName(attributeOrigin);
	}

	if (const char* attributeType = p_element.Attribute("type"))
	{
		type = GetAssetTypeFromName(attributeType);
	}

	if (type == EAssetType::UNKNOWN && !relativePath.empty())
	{
		type = GetAssetTypeFromExtension(std::filesystem::path{ relativePath }.extension().string());
	}

	dependencies.clear();
	unresolvedGUIDs.clear();
	unresolvedReferences.clear();

	if (const auto* guidsNode = p_element.FirstChildElement("unresolved_guids"))
	{
		for (const auto* guidNode = guidsNode->FirstChildElement("guid");
			guidNode;
			guidNode = guidNode->NextSiblingElement("guid"))
		{
			uint64_t unresolvedGUID = 0;

			if (Helpers::XmlUtils::ReadUInt64(*guidNode, "value", unresolvedGUID) && unresolvedGUID != 0)
			{
				unresolvedGUIDs.push_back(unresolvedGUID);
			}
		}
	}

	if (const auto* dependenciesNode = p_element.FirstChildElement("dependencies"))
	{
		for (const auto* dependencyNode = dependenciesNode->FirstChildElement("dependency");
			dependencyNode;
			dependencyNode = dependencyNode->NextSiblingElement("dependency"))
		{
			uint64_t dependency = 0;

			if (Helpers::XmlUtils::ReadUInt64(*dependencyNode, "guid", dependency))
			{
				dependencies.push_back(dependency);
			}
		}
	}

	if (const auto* referencesNode = p_element.FirstChildElement("unresolved_references"))
	{
		for (const auto* referenceNode = referencesNode->FirstChildElement("reference");
			referenceNode;
			referenceNode = referenceNode->NextSiblingElement("reference"))
		{
			if (const char* referencePath = referenceNode->Attribute("path"))
			{
				unresolvedReferences.emplace_back(referencePath);
			}
		}
	}

	return IsValid();
}

bool OvCore::AssetSystem::AssetMetadata::operator==(const AssetMetadata& p_other) const
{
	return	guid == p_other.guid &&
			relativePath == p_other.relativePath &&
			origin == p_other.origin &&
			type == p_other.type &&
			size == p_other.size &&
			lastWriteTime == p_other.lastWriteTime &&
			contentHash == p_other.contentHash &&
			dependencies == p_other.dependencies &&
			unresolvedGUIDs == p_other.unresolvedGUIDs &&
			unresolvedReferences == p_other.unresolvedReferences;
}

bool OvCore::AssetSystem::AssetMetadata::HasContentChanged(const AssetMetadata& p_other) const
{
	return contentHash != p_other.contentHash || size != p_other.size || type != p_other.type;
}

uint64_t OvCore::AssetSystem::ComputeFileHash(const std::filesystem::path& p_path)
{
	std::ifstream stream(p_path, std::ios::binary);

	if (!stream)
	{
		return 0;
	}

	constexpr uint64_t kOffsetBasis = 14695981039346656037ULL;
	constexpr uint64_t kPrime = 1099511628211ULL;

	uint64_t hash = kOffsetBasis;
	std::vector<char> buffer(kHashReadBufferSize);

	while (stream.read(buffer.data(), static_cast<std::streamsize>(buffer.size())) || stream.gcount() > 0)
	{
		const auto readCount = static_cast<size_t>(stream.gcount());

		for (size_t index = 0; index < readCount; ++index)
		{
			hash ^= static_cast<uint64_t>(static_cast<unsigned char>(buffer[index]));
			hash *= kPrime;
		}
	}

	return hash;
}

std::string OvCore::AssetSystem::NormalizeRelativePath(const std::string& p_path)
{
	std::string result = p_path;

	std::replace(result.begin(), result.end(), '\\', '/');

	while (result.starts_with("./"))
	{
		result.erase(0, 2);
	}

	while (!result.empty() && result.front() == '/')
	{
		result.erase(result.begin());
	}

	const auto extensionPosition = result.find_last_of('.');

	if (extensionPosition != std::string::npos && result.find('/', extensionPosition) == std::string::npos)
	{
		result = result.substr(0, extensionPosition) + ToLower(result.substr(extensionPosition));
	}

	return result;
}

bool OvCore::AssetSystem::IsEngineResourcePath(std::string_view p_resourcePath)
{
	return !p_resourcePath.empty() && p_resourcePath.front() == ':';
}

std::string_view OvCore::AssetSystem::GetAssetOriginName(EAssetOrigin p_origin)
{
	return p_origin == EAssetOrigin::ENGINE ? "Engine" : "Project";
}

OvCore::AssetSystem::EAssetOrigin OvCore::AssetSystem::GetAssetOriginFromName(std::string_view p_name)
{
	return p_name == "Engine" ? EAssetOrigin::ENGINE : EAssetOrigin::PROJECT;
}
