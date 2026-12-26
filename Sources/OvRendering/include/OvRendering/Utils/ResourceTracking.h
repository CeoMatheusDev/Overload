/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <span>

#include <OvRendering/Graphics/Texture.h>
#include <OvTools/Utils/OptRef.h>
#include <OvTools/Eventing/Event.h>

namespace OvRendering::Utils::ResourceTracking
{
	/**
	* Structure describing a texture registry entry.
	*/
	struct TextureRegistryEntryDesc
	{
		const uint32_t id;
		const Graphics::Texture* texture;
	};

	extern OvTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureAddedEvent;
	extern OvTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureRemovedEvent;

	/**
	* Start tracking resource events
	* @note Kept for API compatibility: tracking is now driven directly by
	* OvRendering::Graphics::Texture (Vulkan), this call is a no-op anchor.
	*/
	void TrackResources();

	/**
	* Notifies the tracker that a texture was created (called by Graphics::Texture)
	*/
	void NotifyTextureCreated(const Graphics::Texture& p_texture);

	/**
	* Notifies the tracker that a texture was destroyed (called by Graphics::Texture)
	*/
	void NotifyTextureDestroyed(const Graphics::Texture& p_texture);

	/**
	* Returns the texture associated with the given id
	* @param p_id
	*/
	OvTools::Utils::OptRef<const Graphics::Texture> GetTexture(uint32_t p_id);

	/**
	* Returns all the texture ids
	*/
	std::span<const uint32_t> GetTextureIDs();
}
