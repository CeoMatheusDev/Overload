/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <memory>

#include <OvRendering/Backend/RenderingBackend.h>

namespace OvRendering::Backend
{
	class VulkanBackend final : public IRenderingBackend
	{
	public:
		VulkanBackend();
		~VulkanBackend() override;

		void Initialize(const Settings::DriverSettings& p_settings) override;
		void OnFrameCompleted() override;
		void SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height) override;
		void Clear(bool p_colorBuffer, bool p_depthBuffer, bool p_stencilBuffer, const OvMaths::FVector4& p_color) override;
		void Draw(const Data::PipelineState& p_pso, const Resources::IMesh& p_mesh, baregl::types::EPrimitiveMode p_primitiveMode, uint32_t p_instances) override;
		void SetPipelineState(const Data::PipelineState& p_state) override;
		void ResetPipelineState() override;
		Data::PipelineState CreatePipelineState() const override;

		std::string_view GetVendor() const override;
		std::string_view GetHardware() const override;
		std::string_view GetVersion() const override;
		std::string_view GetShadingLanguageVersion() const override;
		Settings::ERenderingBackend GetBackendType() const override;

	private:
		class Impl;
		std::unique_ptr<Impl> m_impl;
	};
}