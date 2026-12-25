/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>

namespace OvCore::AssetSystem
{
	/**
	* Defines the kind of data held by an asset.
	* The asset type drives the importer used, the dependency scanning strategy
	* and the way the editor displays the asset.
	*/
	enum class EAssetType : int
	{
		UNKNOWN = 0,
		SCENE,
		PREFAB,
		MATERIAL,
		MODEL,
		TEXTURE,
		SHADER,
		SHADER_PART,
		SOUND,
		SCRIPT,
		FONT,
		ANIMATION
	};

	/**
	* Returns the asset type matching the given file extension (with or without leading dot).
	* @param p_extension
	*/
	EAssetType GetAssetTypeFromExtension(std::string_view p_extension);

	/**
	* Returns the canonical name of an asset type (Used for serialization).
	* @param p_type
	*/
	std::string_view GetAssetTypeName(EAssetType p_type);

	/**
	* Returns the asset type matching the given canonical name.
	* @param p_name
	*/
	EAssetType GetAssetTypeFromName(std::string_view p_name);

	/**
	* Returns true if the given extension belongs to the engine asset registry.
	* Unknown extensions are ignored by the asset database.
	* @param p_extension
	*/
	bool IsKnownAssetExtension(std::string_view p_extension);

	/**
	* Returns true if the given asset type stores its data as text (XML or script).
	* Text assets are the only ones scanned for dependencies.
	* @param p_type
	*/
	bool IsTextAssetType(EAssetType p_type);

	/**
	* Returns true if the given asset can be referenced by another asset (Every asset does).
	* @param p_type
	*/
	bool CanBeReferenced(EAssetType p_type);
}
