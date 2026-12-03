/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvCore/ResourceManagement/SoundManager.h"

#include <OvDebug/Logger.h>

OvAudio::Resources::Sound* OvCore::ResourceManagement::SoundManager::CreateResource(const std::filesystem::path& p_path)
{
	std::string realPath = GetRealPath(p_path).string();
	OvAudio::Resources::Sound* sound = OvAudio::Resources::Loaders::SoundLoader::Create(realPath);
	if (sound)
	{
		sound->path = p_path.string(); // Keep the resource path rather than its resolved disk path
	}

	return sound;
}

void OvCore::ResourceManagement::SoundManager::DestroyResource(OvAudio::Resources::Sound* p_resource)
{
	OvAudio::Resources::Loaders::SoundLoader::Destroy(p_resource);
}

void OvCore::ResourceManagement::SoundManager::ReloadResource(OvAudio::Resources::Sound* p_resource, const std::filesystem::path& p_path)
{
	if (!p_resource)
		return;
	if (OvAudio::Resources::Loaders::SoundLoader::Reload(*p_resource, GetRealPath(p_path).string()))
		p_resource->path = p_path.string();
	else
		OVLOG_WARNING("Unable to reload sound: " + p_path.string());
}
