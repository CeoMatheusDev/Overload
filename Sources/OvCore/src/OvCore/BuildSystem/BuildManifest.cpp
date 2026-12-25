/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <system_error>

#include <tinyxml2.h>

#include <OvCore/BuildSystem/BuildManifest.h>
#include <OvCore/Helpers/XmlUtils.h>

namespace
{
	constexpr std::string_view kRootElement = "manifest";

	void WriteAsset(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLElement& p_parent, const OvCore::BuildSystem::BuildManifestAsset& p_asset)
	{
		auto* assetNode = p_doc.NewElement("asset");
		OvCore::Helpers::XmlUtils::WriteUInt64(*assetNode, "guid", p_asset.guid);
		assetNode->SetAttribute("path", p_asset.path.c_str());
		assetNode->SetAttribute("type", p_asset.type.c_str());
		OvCore::Helpers::XmlUtils::WriteUInt64(*assetNode, "size", p_asset.size);
		p_parent.InsertEndChild(assetNode);
	}

	std::vector<OvCore::BuildSystem::BuildManifestAsset> ReadAssets(const tinyxml2::XMLElement& p_parent, const char* p_nodeName)
	{
		std::vector<OvCore::BuildSystem::BuildManifestAsset> assets;

		const auto* assetsNode = p_parent.FirstChildElement(p_nodeName);

		if (!assetsNode)
		{
			return assets;
		}

		for (const auto* assetNode = assetsNode->FirstChildElement("asset");
			assetNode;
			assetNode = assetNode->NextSiblingElement("asset"))
		{
			OvCore::BuildSystem::BuildManifestAsset asset;

			OvCore::Helpers::XmlUtils::ReadUInt64(*assetNode, "guid", asset.guid);
			asset.path = OvCore::Helpers::XmlUtils::ReadString(*assetNode, "path");
			asset.type = OvCore::Helpers::XmlUtils::ReadString(*assetNode, "type");
			OvCore::Helpers::XmlUtils::ReadUInt64(*assetNode, "size", asset.size);

			assets.push_back(std::move(asset));
		}

		return assets;
	}
}

size_t OvCore::BuildSystem::BuildManifest::GetAssetCount() const
{
	return assets.size() + engineAssets.size();
}

const OvCore::BuildSystem::BuildManifestAsset* OvCore::BuildSystem::BuildManifest::FindAsset(uint64_t p_guid) const
{
	const auto found = std::find_if(assets.begin(), assets.end(), [p_guid](const BuildManifestAsset& p_asset)
	{
		return p_asset.guid == p_guid;
	});

	if (found != assets.end())
	{
		return &(*found);
	}

	const auto engineFound = std::find_if(engineAssets.begin(), engineAssets.end(), [p_guid](const BuildManifestAsset& p_asset)
	{
		return p_asset.guid == p_guid;
	});

	return engineFound != engineAssets.end() ? &(*engineFound) : nullptr;
}

bool OvCore::BuildSystem::BuildManifest::WriteToFile(const std::filesystem::path& p_path) const
{
	tinyxml2::XMLDocument document;

	document.InsertFirstChild(document.NewDeclaration());

	auto* root = document.NewElement(std::string{ kRootElement }.c_str());
	root->SetAttribute("version", static_cast<unsigned>(formatVersion));
	root->SetAttribute("project", projectName.c_str());
	root->SetAttribute("engine", engineVersion.c_str());
	root->SetAttribute("configuration", configuration.c_str());
	root->SetAttribute("platform", platform.c_str());
	root->SetAttribute("start_scene", startScene.c_str());
	root->SetAttribute("built_at", buildTimestamp.c_str());
	document.InsertEndChild(root);

	auto* assetsNode = document.NewElement("project_assets");
	root->InsertEndChild(assetsNode);

	for (const auto& asset : assets)
	{
		WriteAsset(document, *assetsNode, asset);
	}

	auto* engineAssetsNode = document.NewElement("engine_assets");
	root->InsertEndChild(engineAssetsNode);

	for (const auto& asset : engineAssets)
	{
		WriteAsset(document, *engineAssetsNode, asset);
	}

	std::error_code error;
	std::filesystem::create_directories(p_path.parent_path(), error);

	return document.SaveFile(p_path.string().c_str()) == tinyxml2::XML_SUCCESS;
}

std::optional<OvCore::BuildSystem::BuildManifest> OvCore::BuildSystem::BuildManifest::ReadFromFile(
	const std::filesystem::path& p_path
)
{
	if (!std::filesystem::exists(p_path))
	{
		return std::nullopt;
	}

	tinyxml2::XMLDocument document;

	if (document.LoadFile(p_path.string().c_str()) != tinyxml2::XML_SUCCESS)
	{
		return std::nullopt;
	}

	const auto* root = document.FirstChildElement(std::string{ kRootElement }.c_str());

	if (!root)
	{
		return std::nullopt;
	}

	BuildManifest manifest;

	manifest.formatVersion = root->UnsignedAttribute("version", kFormatVersion);
	manifest.projectName = OvCore::Helpers::XmlUtils::ReadString(*root, "project");
	manifest.engineVersion = OvCore::Helpers::XmlUtils::ReadString(*root, "engine");
	manifest.configuration = OvCore::Helpers::XmlUtils::ReadString(*root, "configuration");
	manifest.platform = OvCore::Helpers::XmlUtils::ReadString(*root, "platform");
	manifest.startScene = OvCore::Helpers::XmlUtils::ReadString(*root, "start_scene");
	manifest.buildTimestamp = OvCore::Helpers::XmlUtils::ReadString(*root, "built_at");
	manifest.assets = ReadAssets(*root, "project_assets");
	manifest.engineAssets = ReadAssets(*root, "engine_assets");

	return manifest;
}
