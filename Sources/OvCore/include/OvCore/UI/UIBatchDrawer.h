/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FVector2.h>
#include <OvRendering/Context/Driver.h>
#include <OvRendering/Data/PipelineState.h>
#include <OvRendering/Resources/DynamicMesh.h>

#include <OvCore/UI/UIBatch.h>

namespace OvCore::UI
{
	/**
	* Uploads a built UI frame to a DynamicMesh and issues one draw per batch.
	* The caller binds the UI program before calling Draw; the texture of each batch is bound by a callback
	* (a template parameter, so no std::function allocation happens per frame).
	* Clipped batches set the scissor box to the clip rectangle converted to framebuffer pixels;
	* unclipped batches use the full viewport.
	*/
	class UIBatchDrawer
	{
	public:
		/**
		* Constructor. Creates the GPU mesh used for every UI frame
		*/
		UIBatchDrawer();

		/**
		* Draws the batches of a frame built by UIBatchBuilder
		* @param p_driver
		* @param p_pso Pipeline state for UI (blending on, depth and culling off). Scissor test is forced on
		* @param p_frame Frame built by UIBatchBuilder for a canvas of p_canvasSize
		* @param p_canvasSize Size of the canvas used to build the frame
		* @param p_viewportSize Size of the target framebuffer in pixels
		* @param p_bindTexture Callable invoked with the texture key of each batch before its draw
		*/
		template<typename TBindTexture>
		void Draw(
			OvRendering::Context::Driver& p_driver,
			OvRendering::Data::PipelineState p_pso,
			const UIBatchBuilder& p_frame,
			const OvMaths::FVector2& p_canvasSize,
			const OvMaths::FVector2& p_viewportSize,
			TBindTexture&& p_bindTexture
		)
		{
			const auto& vertices = p_frame.Vertices();
			const uint32_t quadCount = p_frame.QuadCount();
			if (quadCount == 0)
			{
				return;
			}

			BuildIndices(quadCount);
			m_mesh.Upload(vertices.data(), static_cast<uint32_t>(vertices.size()), m_indices.data(), static_cast<uint32_t>(m_indices.size()));

			p_pso.scissorTest = true;

			const float scaleX = p_viewportSize.x / p_canvasSize.x;
			const float scaleY = p_viewportSize.y / p_canvasSize.y;

			for (const UIBatch& batch : p_frame.Batches())
			{
				if (batch.hasClip)
				{
					const int32_t x = static_cast<int32_t>(batch.clip.min.x * scaleX);
					const int32_t y = static_cast<int32_t>(batch.clip.min.y * scaleY);
					const uint32_t w = static_cast<uint32_t>(batch.clip.size.x * scaleX + 0.5f);
					const uint32_t h = static_cast<uint32_t>(batch.clip.size.y * scaleY + 0.5f);
					p_driver.SetScissor(x, y, w, h);
				}
				else
				{
					p_driver.SetScissor(0, 0, static_cast<uint32_t>(p_viewportSize.x), static_cast<uint32_t>(p_viewportSize.y));
				}

				p_bindTexture(batch.textureKey);
				p_driver.DrawRange(p_pso, m_mesh, batch.firstIndex, batch.indexCount);
			}
		}

	private:
		/**
		* Regenerates the two-triangles-per-quad index sequence, reusing the storage between frames
		* @param p_quadCount
		*/
		void BuildIndices(uint32_t p_quadCount);

	private:
		OvRendering::Resources::DynamicMesh m_mesh;
		std::vector<uint32_t> m_indices;
	};
}
