/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <cctype>
#include <unordered_map>

#include <OvCore/AssetSystem/AssetType.h>

namespace
{
	struct ExtensionDescriptor
	{
		std::string_view extension;
		OvCore::AssetSystem::EAssetType type;
		bool textual;
	};

	/*
	* Single source of truth for the asset extensions supported by the engine.
	* Adding a new asset type only requires a new entry here.
	*/
	constexpr std::array<ExtensionDescriptor, 25> kExtensions = { {
		{ ".ovscene",  OvCore::AssetSystem::EAssetType::SCENE,       true  },
		{ ".ovprefab", OvCore::AssetSystem::EAssetType::PREFAB,      true  },
		{ ".ovmat",    OvCore::AssetSystem::EAssetType::MATERIAL,    true  },
		{ ".ovfx",     OvCore::AssetSystem::EAssetType::SHADER,      true  },
		{ ".ovanim",   OvCore::AssetSystem::EAssetType::ANIMATION,   true  },
		{ ".lua",      OvCore::AssetSystem::EAssetType::SCRIPT,      true  },
		{ ".glsl",     OvCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".vert",     OvCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".frag",     OvCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".geom",     OvCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".comp",     OvCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".fbx",      OvCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".obj",      OvCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".gltf",     OvCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".glb",      OvCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".png",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".jpg",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".jpeg",     OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".bmp",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".tga",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".hdr",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".exr",      OvCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".wav",      OvCore::AssetSystem::EAssetType::SOUND,       false },
		{ ".mp3",      OvCore::AssetSystem::EAssetType::SOUND,       false },
		{ ".ogg",      OvCore::AssetSystem::EAssetType::SOUND,       false }
	} };

	constexpr std::array<std::string_view, 12> kTypeNames = {
		"Unknown", "Scene", "Prefab", "Material", "Model", "Texture",
		"Shader", "ShaderPart", "Sound", "Script", "Font", "Animation"
	};

	std::string NormalizeExtension(std::string_view p_extension)
	{
		std::string extension(p_extension);

		std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char p_character)
		{
			return static_cast<char>(std::tolower(p_character));
		});

		if (!extension.empty() && extension.front() != '.')
		{
			extension.insert(extension.begin(), '.');
		}

		return extension;
	}

	const ExtensionDescriptor* FindDescriptor(std::string_view p_extension)
	{
		const std::string extension = NormalizeExtension(p_extension);

		auto found = std::find_if(kExtensions.begin(), kExtensions.end(), [&extension](const ExtensionDescriptor& p_descriptor)
		{
			return p_descriptor.extension == extension;
		});

		return found != kExtensions.end() ? &(*found) : nullptr;
	}
}

OvCore::AssetSystem::EAssetType OvCore::AssetSystem::GetAssetTypeFromExtension(std::string_view p_extension)
{
	if (const auto* descriptor = FindDescriptor(p_extension))
	{
		return descriptor->type;
	}

	return EAssetType::UNKNOWN;
}

std::string_view OvCore::AssetSystem::GetAssetTypeName(EAssetType p_type)
{
	const auto index = static_cast<size_t>(p_type);

	return index < kTypeNames.size() ? kTypeNames[index] : std::string_view{ "Unknown" };
}

OvCore::AssetSystem::EAssetType OvCore::AssetSystem::GetAssetTypeFromName(std::string_view p_name)
{
	for (size_t index = 0; index < kTypeNames.size(); ++index)
	{
		if (kTypeNames[index] == p_name)
		{
			return static_cast<EAssetType>(index);
		}
	}

	return EAssetType::UNKNOWN;
}

bool OvCore::AssetSystem::IsKnownAssetExtension(std::string_view p_extension)
{
	return FindDescriptor(p_extension) != nullptr;
}

bool OvCore::AssetSystem::IsTextAssetType(EAssetType p_type)
{
	const auto found = std::find_if(kExtensions.begin(), kExtensions.end(), [p_type](const ExtensionDescriptor& p_descriptor)
	{
		return p_descriptor.type == p_type && p_descriptor.textual;
	});

	return found != kExtensions.end();
}

bool OvCore::AssetSystem::CanBeReferenced(EAssetType p_type)
{
	return p_type != EAssetType::UNKNOWN;
}
