/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>

#include <OvRendering/Types/EAccessSpecifier.h>
#include <OvRendering/Types/EBlendingEquation.h>
#include <OvRendering/Types/EBlendingFactor.h>
#include <OvRendering/Types/ECompareFunction.h>
#include <OvRendering/Types/ECullFace.h>
#include <OvRendering/Types/EFormat.h>
#include <OvRendering/Types/EInternalFormat.h>
#include <OvRendering/Types/EPixelDataFormat.h>
#include <OvRendering/Types/EPixelDataType.h>
#include <OvRendering/Types/EPrimitiveMode.h>
#include <OvRendering/Types/ERasterizationMode.h>
#include <OvRendering/Types/EStencilOperation.h>
#include <OvRendering/Types/ETextureFilteringMode.h>
#include <OvRendering/Types/ETextureWrapMode.h>

namespace OvRendering::Utils
{
	/**
	* Converts an internal texture format to its Vulkan equivalent
	*/
	VkFormat ToVkFormat(Types::EInternalFormat p_format);

	/**
	* Converts a pixel data format (+ type) to its Vulkan equivalent
	*/
	VkFormat ToVkFormat(Types::EFormat p_format, Types::EPixelDataType p_type);

	/**
	* Returns the number of bytes per texel for a Vulkan format
	*/
	uint32_t GetFormatBytesPerTexel(VkFormat p_format);

	/**
	* Converts a pixel data type to its size in bytes
	*/
	uint32_t GetPixelDataTypeSize(Types::EPixelDataType p_type);

	/**
	* Returns true if a Vulkan format is a depth/stencil format
	*/
	bool IsDepthFormat(VkFormat p_format);

	/**
	* Returns the image aspect mask of a Vulkan format
	*/
	VkImageAspectFlags GetFormatAspectMask(VkFormat p_format);

	/**
	* Converts a sample count to Vulkan
	*/
	VkSampleCountFlagBits ToVkSamples(uint32_t p_samples);

	/**
	* Converts a primitive mode to Vulkan (unsupported modes fall back to TRIANGLES)
	*/
	VkPrimitiveTopology ToVkPrimitiveTopology(Types::EPrimitiveMode p_mode);

	/**
	* Converts a cull face to Vulkan
	*/
	VkCullModeFlags ToVkCullMode(Types::ECullFace p_face);

	/**
	* Converts a rasterization mode to Vulkan
	*/
	VkPolygonMode ToVkPolygonMode(Types::ERasterizationMode p_mode);

	VkBlendFactor ToVkBlendFactor(Types::EBlendingFactor p_factor);
	VkBlendOp ToVkBlendOp(Types::EBlendingEquation p_equation);
	VkCompareOp ToVkCompareOp(Types::ECompareFunction p_function);
	VkStencilOp ToVkStencilOp(Types::EStencilOperation p_operation);
	VkFilter ToVkFilter(Types::ETextureFilteringMode p_mode);
	VkSamplerAddressMode ToVkAddressMode(Types::ETextureWrapMode p_mode);
	VkBufferUsageFlags ToVkBufferUsage(Types::EAccessSpecifier p_usage);

	/**
	* Converts a float to the closest power-of-two exponent (0..7), for PipelineState::lineWidthPow2
	*/
	uint8_t FloatToPow2(float p_value);

	/**
	* Converts a power-of-two exponent back to a float
	*/
	float Pow2ToFloat(uint8_t p_pow2);
}
