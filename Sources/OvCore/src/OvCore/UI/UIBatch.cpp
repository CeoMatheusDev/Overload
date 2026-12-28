/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>

#include "OvCore/UI/UIBatch.h"

namespace OvCore::UI
{
	namespace
	{
		bool SameRect(const ResolvedRect& p_a, const ResolvedRect& p_b)
		{
			return p_a.min.x == p_b.min.x && p_a.min.y == p_b.min.y && p_a.size.x == p_b.size.x && p_a.size.y == p_b.size.y;
		}

		// Corner order: bottom-left, bottom-right, top-right, top-left
		constexpr float kCornerX[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
		constexpr float kCornerY[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
		constexpr float kCornerU[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
		constexpr float kCornerV[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
	}

	void UIBatchBuilder::Begin(const OvMaths::FVector2& p_canvasSize)
	{
		m_canvasSize = { std::max(1.0f, p_canvasSize.x), std::max(1.0f, p_canvasSize.y) };
		// clear() keeps the capacity: buffers are reused across frames
		m_vertices.clear();
		m_batches.clear();
		m_quadCount = 0;
	}

	void UIBatchBuilder::AddQuad(const UIQuad& p_quad)
	{
		const bool sameState = !m_batches.empty()
			&& m_batches.back().textureKey == p_quad.textureKey
			&& m_batches.back().hasClip == p_quad.hasClip
			&& (!p_quad.hasClip || SameRect(m_batches.back().clip, p_quad.clip));

		if (!sameState)
		{
			UIBatch batch;
			batch.textureKey = p_quad.textureKey;
			batch.hasClip = p_quad.hasClip;
			batch.clip = p_quad.clip;
			batch.firstIndex = static_cast<uint32_t>(m_quadCount * 6);
			batch.indexCount = 0;
			m_batches.push_back(batch);
		}

		// Each quad closes its own range of six indices; indexCount is final once the batch is closed
		m_batches.back().indexCount += 6;

		for (int i = 0; i < 4; ++i)
		{
			const OvMaths::FVector4 local{
				p_quad.rect.min.x + kCornerX[i] * p_quad.rect.size.x,
				p_quad.rect.min.y + kCornerY[i] * p_quad.rect.size.y,
				0.0f,
				1.0f
			};

			const OvMaths::FVector4 canvasPos = p_quad.transform * local;

			UIVertex vertex;
			vertex.x = canvasPos.x / m_canvasSize.x * 2.0f - 1.0f;
			vertex.y = canvasPos.y / m_canvasSize.y * 2.0f - 1.0f;
			vertex.u = p_quad.uvMin.x + kCornerU[i] * (p_quad.uvMax.x - p_quad.uvMin.x);
			vertex.v = p_quad.uvMin.y + kCornerV[i] * (p_quad.uvMax.y - p_quad.uvMin.y);
			vertex.color = p_quad.color;
			m_vertices.push_back(vertex);
		}

		++m_quadCount;
	}

	const std::vector<UIVertex>& UIBatchBuilder::Vertices() const
	{
		return m_vertices;
	}

	const std::vector<UIBatch>& UIBatchBuilder::Batches() const
	{
		return m_batches;
	}

	uint32_t UIBatchBuilder::QuadCount() const
	{
		return m_quadCount;
	}
}
