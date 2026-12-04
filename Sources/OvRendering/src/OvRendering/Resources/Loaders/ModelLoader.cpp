/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <utility>
#include <memory>

#include "OvRendering/Resources/Loaders/ModelLoader.h"

OvRendering::Resources::Parsers::AssimpParser OvRendering::Resources::Loaders::ModelLoader::__ASSIMP;

OvRendering::Resources::Model* OvRendering::Resources::Loaders::ModelLoader::Create(
	const std::string& p_filepath,
	Parsers::EModelParserFlags p_parserFlags,
	bool p_generateEmbeddedAssets
)
{
	// Model's destructor is private; the deleter is defined in its friend loader.
	auto deleter = [](Model* model) { delete model; };
	std::unique_ptr<Model, decltype(deleter)> result(new Model(p_filepath), deleter);

	if (__ASSIMP.LoadModel(
		p_filepath,
		result->m_meshes,
		result->m_materialNames,
		result->m_skeleton,
		result->m_animations,
		result->m_embeddedMaterials,
		result->m_embeddedTextures,
		p_parserFlags,
		p_generateEmbeddedAssets
	))
	{
		result->ComputeBoundingSphere();
		return result.release();
	}

	return nullptr;
}

void OvRendering::Resources::Loaders::ModelLoader::Reload(
	Model& p_model,
	const std::string& p_filePath,
	Parsers::EModelParserFlags p_parserFlags,
	bool p_generateEmbeddedAssets
)
{
	auto deleter = [](Model* model) { delete model; };
	std::unique_ptr<Model, decltype(deleter)> newModel(
		Create(p_filePath, p_parserFlags, p_generateEmbeddedAssets), deleter
	);

	if (newModel)
	{
		// The temporary now owns the old meshes and destroys them (and their GPU buffers).
		p_model.m_meshes.swap(newModel->m_meshes);
		p_model.m_materialNames = std::move(newModel->m_materialNames);
		p_model.m_embeddedMaterials = std::move(newModel->m_embeddedMaterials);
		p_model.m_embeddedTextures = std::move(newModel->m_embeddedTextures);
		p_model.m_skeleton = std::move(newModel->m_skeleton);
		p_model.m_animations = std::move(newModel->m_animations);
		p_model.m_boundingSphere = newModel->m_boundingSphere;
	}
}

bool OvRendering::Resources::Loaders::ModelLoader::Destroy(Model*& p_modelInstance)
{
	if (p_modelInstance)
	{
		delete p_modelInstance;
		p_modelInstance = nullptr;

		return true;
	}

	return false;
}
