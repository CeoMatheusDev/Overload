/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

/*
* Headless test of the parts of the engine that do not need a graphics context:
* the asset database (GUIDs, metadata, validation) and the build pipeline
* (staging, manifest, report).
*
* It is meant to be built by Tests/CoreSystems/run.sh, which compiles the
* required translation units directly with the system compiler.
*/
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

#include <OvCore/AssetSystem/AssetDatabase.h>
#include <OvCore/BuildSystem/BuildManifest.h>
#include <OvCore/BuildSystem/BuildPipeline.h>

namespace fs = std::filesystem;

static void WriteFile(const fs::path& p_path, const std::string& p_content)
{
	fs::create_directories(p_path.parent_path());
	std::ofstream stream{ p_path, std::ios::binary };
	stream << p_content;
}

int main()
{
	const fs::path root = fs::temp_directory_path() / "ov_systems_test";
	fs::remove_all(root);

	const fs::path assets = root / "Assets";
	const fs::path engineAssets = root / "EngineAssets";
	const fs::path builder = root / "Builder" / "Release";
	const fs::path output = root / "Build";

	WriteFile(assets / "Scenes" / "Main.ovscene", "<root><actors></actors></root>");
	WriteFile(assets / "Textures" / "player.png", "PNGDATA");
	WriteFile(assets / "Materials" / "mat.ovmat", "<material></material>");
	WriteFile(engineAssets / "Textures" / "engine.png", "ENGINEPNG");
	WriteFile(builder / "OvGame", "BINARY");

	/* Asset database */
	OvCore::AssetSystem::AssetDatabase database{ assets, engineAssets };
	const auto report = database.Refresh();
	std::cout << "Indexed assets: " << report.assetCount << "\n";
	assert(report.succeeded);

	assert(database.GetAssets().size() >= 3);
	const fs::path scenePath = assets / "Scenes" / "Main.ovscene";
	const auto sceneGUID = database.GetGUID("Scenes/Main.ovscene");
	assert(sceneGUID != 0);
	assert(fs::exists(fs::path{ scenePath.string() + ".meta" }));
	assert(database.GetMetadata(sceneGUID) != nullptr);
	assert(database.GetMetadata("Scenes/Main.ovscene", OvCore::AssetSystem::EAssetOrigin::PROJECT) != nullptr);
	assert(database.GetAbsolutePath(sceneGUID) == scenePath);
	assert(database.GetResourcePath(sceneGUID) == "Scenes/Main.ovscene");

	const auto validation = database.Validate();
	assert(validation.IsValid());
	std::cout << "Validation:\n" << validation.ToString() << "\n";

	/* Build pipeline */
	OvCore::BuildSystem::BuildSettings settings;
	settings.projectName = "RuntimeTest";
	settings.executableName = "RuntimeTest";
	settings.configuration = OvCore::BuildSystem::EBuildConfiguration::RELEASE;
	settings.outputDirectory = output;
	settings.projectRoot = root;
	settings.projectAssetsPath = assets;
	settings.engineAssetsPath = engineAssets;
	settings.binariesPath = builder;
	settings.startScene = "Scenes/Main.ovscene";
	settings.projectSettings["start_scene"] = "Scenes/Main.ovscene";
	settings.projectSettings["executable_name"] = "RuntimeTest";

	OvCore::BuildSystem::BuildContext context;
	context.settings = settings;
	context.assetDatabase = &database;

	auto pipeline = OvCore::BuildSystem::BuildPipeline::CreateDefault();
	const bool succeeded = pipeline.Run(context);

	std::cout << context.report.GetSummary() << "\n";
	assert(succeeded);

	assert(fs::exists(output / "RuntimeTest"));                       /* renamed binary */
	assert(fs::exists(output / "Data" / "User" / "Game.ini"));
	assert(fs::exists(output / "Data" / "User" / "Assets" / "Scenes" / "Main.ovscene"));
	assert(fs::exists(output / "Data" / "Engine" / "Textures" / "engine.png"));
	assert(fs::exists(output / "Data" / "build.manifest"));
	assert(fs::exists(output / "Data" / "build_report.json"));
	assert(!fs::exists(output / "Data" / "User" / "Assets" / "Scenes" / "Main.ovscene.meta"));

	const auto manifest = OvCore::BuildSystem::BuildManifest::ReadFromFile(output / OvCore::BuildSystem::BuildManifest::kFileName);
	assert(manifest.has_value());
	assert(manifest->projectName == "RuntimeTest");
	assert(manifest->GetAssetCount() >= 2);
	assert(manifest->FindAsset(sceneGUID) != nullptr);
	std::cout << "Engine assets in manifest: " << manifest->engineAssets.size() << "\n";
	assert(manifest->engineAssets.size() == 2);

	std::cout << "Manifest assets: " << manifest->GetAssetCount() << "\n";
	std::cout << "ALL TESTS PASSED\n";

	fs::remove_all(root);
	return 0;
}
