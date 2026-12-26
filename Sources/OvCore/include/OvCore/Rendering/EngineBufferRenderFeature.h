/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <chrono>
#include <map>
#include <stack>

#include <OvMaths/FMatrix4.h>
#include <OvMaths/FVector3.h>

#include <OvRendering/Features/ARenderFeature.h>
#include <OvRendering/Entities/Camera.h>

namespace OvCore::Rendering
{
	/**
	* Render feature handling engine buffer (UBO) updates
	*/
	class EngineBufferRenderFeature : public OvRendering::Features::ARenderFeature
	{
	public:
		/**
		* Constructor
		* @param p_renderer
		* @param p_executionPolicy
		*/
		EngineBufferRenderFeature(
			OvRendering::Core::CompositeRenderer& p_renderer,
			OvRendering::Features::EFeatureExecutionPolicy p_executionPolicy
		);

		/**
		* Replace the current camera data in the engine buffer by the provided camera
		* @param p_camera
		*/
		void SetCamera(const OvRendering::Entities::Camera& p_camera);

	protected:
		virtual void OnBeginFrame(const OvRendering::Data::FrameDescriptor& p_frameDescriptor) override;
		virtual void OnEndFrame() override;
		virtual void OnBeforeDraw(OvRendering::Data::PipelineState& p_pso, const OvRendering::Entities::Drawable& p_drawable) override;

	private:
		// CPU mirror of the EngineUBO std140 block (see EngineUBO.ovfxh):
		// mat4 model, mat4 view, mat4 projection, vec3 viewPos, float time, mat4 userMatrix.
		// The explicit padding reproduces the std140 layout (vec3 at offset 192,
		// time at 204, user matrix 16-aligned at 208, total size 272).
		struct EngineUBOData
		{
			OvMaths::FMatrix4 modelMatrix;
			OvMaths::FMatrix4 viewMatrix;
			OvMaths::FMatrix4 projectionMatrix;
			OvMaths::FVector3 viewPosition;
			float elapsedTime = 0.0f;
			std::byte padding[4] = {};
			OvMaths::FMatrix4 userMatrix;
		};

		void UploadUBO();

	protected:
		std::chrono::high_resolution_clock::time_point m_startTime;
		EngineUBOData m_uboData;
	};
}
