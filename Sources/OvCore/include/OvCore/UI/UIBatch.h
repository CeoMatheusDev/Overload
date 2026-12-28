/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <OvMaths/FMatrix4.h>
#include <OvMaths/FVector2.h>

#include <OvCore/UI/RectLayout.h>

namespace OvCore::UI
{
	/**
	* Vertex consumed by the runtime UI shader. Position is already in normalized device coordinates
	*/
	struct UIVertex
	{
		float x, y;
		float u, v;
		uint32_t color; // RGBA8, packed little-endian (R in the lowest byte)
	};

	/**
	* Quad submitted to the batcher. Corners are computed as transform * (rect.min + corner * rect.size),
	* so rect lives in local space and transform maps local space into canvas space (origin bottom-left).
	* Use an identity transform when rect is already expressed in canvas space.
	*/
	struct UIQuad
	{
		ResolvedRect rect;
		OvMaths::FMatrix4 transform = OvMaths::FMatrix4::Identity;
		OvMaths::FVector2 uvMin{ 0.0f, 0.0f };
		OvMaths::FVector2 uvMax{ 1.0f, 1.0f };
		uint32_t color = 0xFFFFFFFFu;
		uint64_t textureKey = 0; // baregl::Texture* of the quad texture, 0 for none; quads with different keys are never merged
		bool hasClip = false;
		ResolvedRect clip; // Canvas-space clip rectangle, used when hasClip is true
	};

	/**
	* A contiguous range of indices sharing the same texture and clip state
	*/
	struct UIBatch
	{
		uint64_t textureKey = 0;
		bool hasClip = false;
		ResolvedRect clip;
		uint32_t firstIndex = 0;
		uint32_t indexCount = 0;
	};

	/**
	* Converts UI quads into batched, NDC-space geometry.
	* Storage is owned by the builder and reused between frames: after warm-up, building a frame does not allocate.
	* Indices are always the sequence of quads (0,1,2, 2,3,0), so the index buffer can be generated once and reused.
	*/
	class UIBatchBuilder
	{
	public:
		/**
		* Starts a new frame for a canvas of the given size. Previous frame data is discarded, memory is kept.
		* Vertices() and Batches() are valid until the next Begin()
		* @param p_canvasSize
		*/
		void Begin(const OvMaths::FVector2& p_canvasSize);

		/**
		* Appends a quad. Quads are emitted in submission order; a batch is closed whenever texture or clip changes
		* @param p_quad
		*/
		void AddQuad(const UIQuad& p_quad);

		/**
		* Vertices of the frame (4 per quad)
		*/
		const std::vector<UIVertex>& Vertices() const;

		/**
		* Batches of the frame, in draw order
		*/
		const std::vector<UIBatch>& Batches() const;

		/**
		* Number of quads submitted in the current frame
		*/
		uint32_t QuadCount() const;

	private:
		OvMaths::FVector2 m_canvasSize{ 1.0f, 1.0f };
		std::vector<UIVertex> m_vertices;
		std::vector<UIBatch> m_batches;
		uint32_t m_quadCount = 0;
	};
}
