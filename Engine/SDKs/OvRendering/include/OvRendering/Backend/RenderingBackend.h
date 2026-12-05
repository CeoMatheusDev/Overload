/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>
#include <memory>
#include <array>
#include <optional>

#include <OvMaths/FVector4.h>
#include <OvRendering/Data/PipelineState.h>
#include <OvRendering/Resources/IMesh.h>
#include <OvRendering/Settings/DriverSettings.h>
#include <OvRendering/Settings/ECullingOptions.h>
#include <OvRendering/Settings/ERenderingBackend.h>

#include <baregl/types/ERenderingCapability.h>
#include <baregl/types/EPrimitiveMode.h>
#include <baregl/types/ERasterizationMode.h>
#include <baregl/types/EComparaisonAlgorithm.h>
#include <baregl/types/EOperation.h>
#include <baregl/types/ECullFace.h>
#include <baregl/types/EPixelDataFormat.h>
#include <baregl/types/EPixelDataType.h>

namespace OvRendering::Backend
{
	/**
	* Abstract interface for rendering backends
	*/
	class IRenderingBackend
	{
	public:
		virtual ~IRenderingBackend() = default;

		/**
		* Initialize the backend
		*/
		virtual void Initialize(const Settings::DriverSettings& p_settings) = 0;

		/**
		* Called when frame is completed
		*/
		virtual void OnFrameCompleted() = 0;

		/**
		* Set viewport
		*/
		virtual void SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height) = 0;

		/**
		* Clear screen
		*/
		virtual void Clear(bool p_colorBuffer, bool p_depthBuffer, bool p_stencilBuffer, const OvMaths::FVector4& p_color) = 0;

		/**
		* Draw a mesh
		*/
		virtual void Draw(const Data::PipelineState& p_pso, const Resources::IMesh& p_mesh, baregl::types::EPrimitiveMode p_primitiveMode, uint32_t p_instances) = 0;

		/**
		* Set pipeline state
		*/
		virtual void SetPipelineState(const Data::PipelineState& p_state) = 0;

		/**
		* Reset pipeline state to default
		*/
		virtual void ResetPipelineState() = 0;

		/**
		* Create pipeline state from default
		*/
		virtual Data::PipelineState CreatePipelineState() const = 0;

		/**
		* Get vendor string
		*/
		virtual std::string_view GetVendor() const = 0;

		/**
		* Get hardware string
		*/
		virtual std::string_view GetHardware() const = 0;

		/**
		* Get version string
		*/
		virtual std::string_view GetVersion() const = 0;

		/**
		* Get shading language version
		*/
		virtual std::string_view GetShadingLanguageVersion() const = 0;

		/**
		* Get backend type
		*/
		virtual Settings::ERenderingBackend GetBackendType() const = 0;
	};

	/**
	* Factory function to create backend
	*/
	std::unique_ptr<IRenderingBackend> CreateBackend(Settings::ERenderingBackend p_backendType);
}