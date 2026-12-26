/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <OvRendering/Utils/Conversions.h>

namespace OvRendering::Utils
{
	VkFormat ToVkFormat(Types::EInternalFormat p_format)
	{
		using namespace Types;
		switch (p_format)
		{
		case EInternalFormat::DEPTH_COMPONENT:		return VK_FORMAT_D32_SFLOAT;
		case EInternalFormat::DEPTH_COMPONENT32F:		return VK_FORMAT_D32_SFLOAT;
		case EInternalFormat::DEPTH_STENCIL:			return VK_FORMAT_D24_UNORM_S8_UINT;
		case EInternalFormat::DEPTH24_STENCIL8:		return VK_FORMAT_D24_UNORM_S8_UINT;
		case EInternalFormat::RED:					return VK_FORMAT_R8_UNORM;
		case EInternalFormat::R8:					return VK_FORMAT_R8_UNORM;
		case EInternalFormat::RG:					return VK_FORMAT_R8G8_UNORM;
		case EInternalFormat::RG8:					return VK_FORMAT_R8G8_UNORM;
		case EInternalFormat::RGB:					return VK_FORMAT_R8G8B8_UNORM;
		case EInternalFormat::RGB8:					return VK_FORMAT_R8G8B8_UNORM;
		case EInternalFormat::RGBA:					return VK_FORMAT_R8G8B8A8_UNORM;
		case EInternalFormat::RGBA8:				return VK_FORMAT_R8G8B8A8_UNORM;
		case EInternalFormat::SRGB8_ALPHA8:			return VK_FORMAT_R8G8B8A8_SRGB;
		case EInternalFormat::R16F:					return VK_FORMAT_R16_SFLOAT;
		case EInternalFormat::RG16F:				return VK_FORMAT_R16G16_SFLOAT;
		case EInternalFormat::RGB16F:				return VK_FORMAT_R16G16B16_SFLOAT;
		case EInternalFormat::RGBA16F:				return VK_FORMAT_R16G16B16A16_SFLOAT;
		case EInternalFormat::R32F:					return VK_FORMAT_R32_SFLOAT;
		case EInternalFormat::RG32F:					return VK_FORMAT_R32G32_SFLOAT;
		case EInternalFormat::RGB32F:				return VK_FORMAT_R32G32B32_SFLOAT;
		case EInternalFormat::RGBA32F:				return VK_FORMAT_R32G32B32A32_SFLOAT;
		default:									return VK_FORMAT_R8G8B8A8_UNORM;
		}
	}

	VkFormat ToVkFormat(Types::EFormat p_format, Types::EPixelDataType p_type)
	{
		using namespace Types;
		const bool isFloat = p_type == EPixelDataType::FLOAT || p_type == EPixelDataType::DOUBLE;
		switch (p_format)
		{
		case EFormat::RED:				return isFloat ? VK_FORMAT_R32_SFLOAT : VK_FORMAT_R8_UNORM;
		case EFormat::RG:				return isFloat ? VK_FORMAT_R32G32_SFLOAT : VK_FORMAT_R8G8_UNORM;
		case EFormat::RGB:				return isFloat ? VK_FORMAT_R32G32B32_SFLOAT : VK_FORMAT_R8G8B8_UNORM;
		case EFormat::BGR:				return isFloat ? VK_FORMAT_R32G32B32_SFLOAT : VK_FORMAT_B8G8R8_UNORM;
		case EFormat::RGBA:				return isFloat ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM;
		case EFormat::BGRA:				return isFloat ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_B8G8R8A8_UNORM;
		case EFormat::DEPTH_COMPONENT:	return VK_FORMAT_D32_SFLOAT;
		case EFormat::DEPTH_STENCIL:	return VK_FORMAT_D24_UNORM_S8_UINT;
		default:						return VK_FORMAT_R8G8B8A8_UNORM;
		}
	}

	uint32_t GetFormatBytesPerTexel(VkFormat p_format)
	{
		switch (p_format)
		{
		case VK_FORMAT_R8_UNORM:				return 1;
		case VK_FORMAT_R8G8_UNORM:				return 2;
		case VK_FORMAT_R8G8B8_UNORM:			return 3;
		case VK_FORMAT_B8G8R8_UNORM:			return 3;
		case VK_FORMAT_R8G8B8A8_UNORM:			return 4;
		case VK_FORMAT_B8G8R8A8_UNORM:			return 4;
		case VK_FORMAT_R8G8B8A8_SRGB:			return 4;
		case VK_FORMAT_R16_SFLOAT:				return 2;
		case VK_FORMAT_R16G16_SFLOAT:			return 4;
		case VK_FORMAT_R16G16B16_SFLOAT:		return 6;
		case VK_FORMAT_R16G16B16A16_SFLOAT:		return 8;
		case VK_FORMAT_R32_SFLOAT:				return 4;
		case VK_FORMAT_R32G32_SFLOAT:			return 8;
		case VK_FORMAT_R32G32B32_SFLOAT:		return 12;
		case VK_FORMAT_R32G32B32A32_SFLOAT:		return 16;
		case VK_FORMAT_D32_SFLOAT:				return 4;
		case VK_FORMAT_D24_UNORM_S8_UINT:		return 4;
		default:								return 4;
		}
	}

	uint32_t GetPixelDataTypeSize(Types::EPixelDataType p_type)
	{
		using namespace Types;
		switch (p_type)
		{
		case EPixelDataType::BYTE:			return 1;
		case EPixelDataType::UNSIGNED_BYTE: return 1;
		case EPixelDataType::SHORT:			return 2;
		case EPixelDataType::UNSIGNED_SHORT: return 2;
		case EPixelDataType::INT:			return 4;
		case EPixelDataType::UNSIGNED_INT:	return 4;
		case EPixelDataType::FLOAT:			return 4;
		case EPixelDataType::DOUBLE:		return 8;
		default:							return 1;
		}
	}

	bool IsDepthFormat(VkFormat p_format)
	{
		return p_format == VK_FORMAT_D32_SFLOAT ||
			p_format == VK_FORMAT_D24_UNORM_S8_UINT ||
			p_format == VK_FORMAT_D16_UNORM ||
			p_format == VK_FORMAT_D32_SFLOAT_S8_UINT;
	}

	VkImageAspectFlags GetFormatAspectMask(VkFormat p_format)
	{
		if (p_format == VK_FORMAT_D32_SFLOAT_S8_UINT || p_format == VK_FORMAT_D24_UNORM_S8_UINT)
			return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
		if (IsDepthFormat(p_format))
			return VK_IMAGE_ASPECT_DEPTH_BIT;
		return VK_IMAGE_ASPECT_COLOR_BIT;
	}

	VkSampleCountFlagBits ToVkSamples(uint32_t p_samples)
	{
		switch (p_samples)
		{
		case 1:		return VK_SAMPLE_COUNT_1_BIT;
		case 2:		return VK_SAMPLE_COUNT_2_BIT;
		case 4:		return VK_SAMPLE_COUNT_4_BIT;
		case 8:		return VK_SAMPLE_COUNT_8_BIT;
		case 16:	return VK_SAMPLE_COUNT_16_BIT;
		default:	return VK_SAMPLE_COUNT_1_BIT;
		}
	}

	VkPrimitiveTopology ToVkPrimitiveTopology(Types::EPrimitiveMode p_mode)
	{
		using namespace Types;
		switch (p_mode)
		{
		case EPrimitiveMode::POINTS:			return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		case EPrimitiveMode::LINES:				return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case EPrimitiveMode::LINE_LOOP:			return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
		case EPrimitiveMode::LINE_STRIP:		return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
		case EPrimitiveMode::TRIANGLES:			return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		case EPrimitiveMode::TRIANGLE_STRIP:		return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
		case EPrimitiveMode::TRIANGLE_FAN:		return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN;
		default:								return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		}
	}

	VkCullModeFlags ToVkCullMode(Types::ECullFace p_face)
	{
		using namespace Types;
		switch (p_face)
		{
		case ECullFace::FRONT:			return VK_CULL_MODE_FRONT_BIT;
		case ECullFace::BACK:			return VK_CULL_MODE_BACK_BIT;
		case ECullFace::FRONT_AND_BACK:	return VK_CULL_MODE_FRONT_AND_BACK;
		default:						return VK_CULL_MODE_BACK_BIT;
		}
	}

	VkPolygonMode ToVkPolygonMode(Types::ERasterizationMode p_mode)
	{
		using namespace Types;
		switch (p_mode)
		{
		case ERasterizationMode::POINT: return VK_POLYGON_MODE_POINT;
		case ERasterizationMode::LINE:	return VK_POLYGON_MODE_LINE;
		case ERasterizationMode::FILL:	return VK_POLYGON_MODE_FILL;
		default:						return VK_POLYGON_MODE_FILL;
		}
	}

	VkBlendFactor ToVkBlendFactor(Types::EBlendingFactor p_factor)
	{
		using namespace Types;
		switch (p_factor)
		{
		case EBlendingFactor::ZERO:						return VK_BLEND_FACTOR_ZERO;
		case EBlendingFactor::ONE:						return VK_BLEND_FACTOR_ONE;
		case EBlendingFactor::SRC_COLOR:				return VK_BLEND_FACTOR_SRC_COLOR;
		case EBlendingFactor::ONE_MINUS_SRC_COLOR:		return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
		case EBlendingFactor::DST_COLOR:				return VK_BLEND_FACTOR_DST_COLOR;
		case EBlendingFactor::ONE_MINUS_DST_COLOR:		return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
		case EBlendingFactor::SRC_ALPHA:				return VK_BLEND_FACTOR_SRC_ALPHA;
		case EBlendingFactor::ONE_MINUS_SRC_ALPHA:		return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		case EBlendingFactor::DST_ALPHA:				return VK_BLEND_FACTOR_DST_ALPHA;
		case EBlendingFactor::ONE_MINUS_DST_ALPHA:		return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
		case EBlendingFactor::CONSTANT_COLOR:			return VK_BLEND_FACTOR_CONSTANT_COLOR;
		case EBlendingFactor::ONE_MINUS_CONSTANT_COLOR: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
		case EBlendingFactor::CONSTANT_ALPHA:			return VK_BLEND_FACTOR_CONSTANT_ALPHA;
		case EBlendingFactor::ONE_MINUS_CONSTANT_ALPHA: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
		case EBlendingFactor::SRC_ALPHA_SATURATE:		return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
		case EBlendingFactor::SRC1_COLOR:				return VK_BLEND_FACTOR_SRC1_COLOR;
		case EBlendingFactor::ONE_MINUS_SRC1_COLOR:		return VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR;
		case EBlendingFactor::SRC1_ALPHA:				return VK_BLEND_FACTOR_SRC1_ALPHA;
		case EBlendingFactor::ONE_MINUS_SRC1_ALPHA:		return VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA;
		default:										return VK_BLEND_FACTOR_ZERO;
		}
	}

	VkBlendOp ToVkBlendOp(Types::EBlendingEquation p_equation)
	{
		using namespace Types;
		switch (p_equation)
		{
		case EBlendingEquation::FUNC_ADD:				return VK_BLEND_OP_ADD;
		case EBlendingEquation::FUNC_SUBTRACT:			return VK_BLEND_OP_SUBTRACT;
		case EBlendingEquation::FUNC_REVERSE_SUBTRACT:	return VK_BLEND_OP_REVERSE_SUBTRACT;
		case EBlendingEquation::MIN:					return VK_BLEND_OP_MIN;
		case EBlendingEquation::MAX:					return VK_BLEND_OP_MAX;
		default:										return VK_BLEND_OP_ADD;
		}
	}

	VkCompareOp ToVkCompareOp(Types::ECompareFunction p_function)
	{
		using namespace Types;
		switch (p_function)
		{
		case ECompareFunction::NEVER:			return VK_COMPARE_OP_NEVER;
		case ECompareFunction::LESS:			return VK_COMPARE_OP_LESS;
		case ECompareFunction::EQUAL:			return VK_COMPARE_OP_EQUAL;
		case ECompareFunction::LESS_EQUAL:		return VK_COMPARE_OP_LESS_OR_EQUAL;
		case ECompareFunction::GREATER:			return VK_COMPARE_OP_GREATER;
		case ECompareFunction::NOT_EQUAL:		return VK_COMPARE_OP_NOT_EQUAL;
		case ECompareFunction::GREATER_EQUAL:	return VK_COMPARE_OP_GREATER_OR_EQUAL;
		case ECompareFunction::ALWAYS:			return VK_COMPARE_OP_ALWAYS;
		default:								return VK_COMPARE_OP_ALWAYS;
		}
	}

	VkStencilOp ToVkStencilOp(Types::EStencilOperation p_operation)
	{
		using namespace Types;
		switch (p_operation)
		{
		case EStencilOperation::ZERO:			return VK_STENCIL_OP_ZERO;
		case EStencilOperation::KEEP:			return VK_STENCIL_OP_KEEP;
		case EStencilOperation::REPLACE:		return VK_STENCIL_OP_REPLACE;
		case EStencilOperation::INCREMENT:		return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
		case EStencilOperation::INCREMENT_WRAP:	return VK_STENCIL_OP_INCREMENT_AND_WRAP;
		case EStencilOperation::DECREMENT:		return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
		case EStencilOperation::DECREMENT_WRAP:	return VK_STENCIL_OP_DECREMENT_AND_WRAP;
		case EStencilOperation::INVERT:			return VK_STENCIL_OP_INVERT;
		default:								return VK_STENCIL_OP_KEEP;
		}
	}

	VkFilter ToVkFilter(Types::ETextureFilteringMode p_mode)
	{
		using namespace Types;
		switch (p_mode)
		{
		case ETextureFilteringMode::NEAREST:
		case ETextureFilteringMode::NEAREST_MIPMAP_NEAREST:
		case ETextureFilteringMode::NEAREST_MIPMAP_LINEAR:
			return VK_FILTER_NEAREST;
		default:
			return VK_FILTER_LINEAR;
		}
	}

	VkSamplerAddressMode ToVkAddressMode(Types::ETextureWrapMode p_mode)
	{
		using namespace Types;
		switch (p_mode)
		{
		case ETextureWrapMode::REPEAT:				return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		case ETextureWrapMode::CLAMP_TO_EDGE:		return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
		case ETextureWrapMode::CLAMP_TO_BORDER:		return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		case ETextureWrapMode::MIRRORED_REPEAT:		return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
		case ETextureWrapMode::MIRROR_CLAMP_TO_EDGE:	return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;
		default:									return VK_SAMPLER_ADDRESS_MODE_REPEAT;
		}
	}

	uint8_t FloatToPow2(float p_value)
	{
		if (p_value <= 1.0f)
			return 0;
		uint8_t result = 0;
		float v = p_value;
		while (v >= 2.0f && result < 7)
		{
			v *= 0.5f;
			++result;
		}
		return result;
	}

	float Pow2ToFloat(uint8_t p_pow2)
	{
		return static_cast<float>(1u << (p_pow2 & 0x7u));
	}

	VkBufferUsageFlags ToVkBufferUsage(Types::EAccessSpecifier p_usage)
	{
		// Overload buffers are host-visible, so the former GL access hint no
		// longer changes the Vulkan usage flags: UNIFORM/SHADER_STORAGE
		// buffers also get STORAGE/UNIFORM usage (see OvRendering::Graphics::Buffer).
		(void)p_usage;
		return VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
			VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	}
}
