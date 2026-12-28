/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FVector2.h>
#include <OvRendering/Resources/DynamicMesh.h>

#include <OvCore/UI/UIBatch.h>

namespace OvCore::UI
{
	/**
	* Integer scissor box in framebuffer pixels
	*/
	struct UIScissorBox
	{
		int32_t x = 0;
		int32_t y = 0;
		uint32_t width = 0;
		uint32_t height = 0;
	};

	/**
	* Uploads a built UI frame to the GPU mesh and invokes a callback for each batch.
	* The callback receives the batch and the scissor box it must draw with (the clip rectangle converted to
	* framebuffer pixels, or the full viewport for unclipped batches). Drawing, texture binding and scissor
	* application are the caller's job, so the same drawer works with the regular material/draw path.
	*/
	class UIBatchDrawer
	{
	public:
		/**
		* Constructor. Creates the GPU mesh used for every UI frame
		*/
		UIBatchDrawer();

		/**
		* Uploads the frame and calls p_drawBatch once per batch, in draw order
		* @param p_frame Frame built by UIBatchBuilder for a canvas of p_canvasSize
		* @param p_canvasSize Size of the canvas used to build the frame
		* @param p_viewportSize Size of the target framebuffer in pixels
		* @param p_drawBatch Callable invoked as p_drawBatch(const UIBatch&, const UIScissorBox&)
		*/
		template<typename TDrawBatch>
		void Draw(
			const UIBatchBuilder& p_frame,
			const OvMaths::FVector2& p_canvasSize,
			const OvMaths::FVector2& p_viewportSize,
			TDrawBatch&& p_drawBatch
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

			const float scaleX = p_viewportSize.x / p_canvasSize.x;
			const float scaleY = p_viewportSize.y / p_canvasSize.y;
			const UIScissorBox fullViewport{ 0, 0, static_cast<uint32_t>(p_viewportSize.x), static_cast<uint32_t>(p_viewportSize.y) };

			for (const UIBatch& batch : p_frame.Batches())
			{
				UIScissorBox scissor = fullViewport;
				if (batch.hasClip)
				{
					scissor.x = static_cast<int32_t>(batch.clip.min.x * scaleX);
					scissor.y = static_cast<int32_t>(batch.clip.min.y * scaleY);
					scissor.width = static_cast<uint32_t>(batch.clip.size.x * scaleX + 0.5f);
					scissor.height = static_cast<uint32_t>(batch.clip.size.y * scaleY + 0.5f);
				}

				p_drawBatch(batch, scissor);
			}
		}

		/**
		* Returns the GPU mesh holding the vertices and indices of the last uploaded frame
		*/
		OvRendering::Resources::DynamicMesh& GetMesh();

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
