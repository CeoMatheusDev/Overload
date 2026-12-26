/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstring>
#include <format>
#include <sstream>

#include <glslang/Public/ShaderLang.h>
#include <glslang/Public/ResourceLimits.h>
#include <SPIRV/GlslangToSpv.h>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvMaths/FMatrix3.h>
#include <OvMaths/FMatrix4.h>
#include <OvMaths/FVector2.h>
#include <OvMaths/FVector3.h>
#include <OvMaths/FVector4.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/ShaderProgram.h>
#include <OvRendering/Graphics/Texture.h>

namespace OvRendering::Graphics
{
	namespace
	{
		constexpr uint32_t kStorageClassUniformConstant = 0;
		constexpr uint32_t kStorageClassUniform = 2;

		std::string NormalizeVersion(const std::string& p_source)
		{
			std::string result = p_source;
			auto replaceAll = [&result](const std::string& from, const std::string& to) {
				size_t pos = 0;
				while ((pos = result.find(from, pos)) != std::string::npos)
				{
					result.replace(pos, from.size(), to);
					pos += to.size();
				}
			};
			replaceAll("#version 450 core", "#version 450");
			replaceAll("#version 330 core", "#version 450");
			replaceAll("#version 330", "#version 450");
			return result;
		}

		Types::EUniformType GlslTypeToUniformType(const std::string& p_type)
		{
			using namespace Types;
			if (p_type == "bool") return EUniformType::BOOL;
			if (p_type == "int") return EUniformType::INT;
			if (p_type == "uint") return EUniformType::UNSIGNED_INT;
			if (p_type == "float") return EUniformType::FLOAT;
			if (p_type == "vec2") return EUniformType::FLOAT_VEC2;
			if (p_type == "vec3") return EUniformType::FLOAT_VEC3;
			if (p_type == "vec4") return EUniformType::FLOAT_VEC4;
			if (p_type == "mat3") return EUniformType::FLOAT_MAT3;
			if (p_type == "mat4") return EUniformType::FLOAT_MAT4;
			if (p_type == "sampler2D") return EUniformType::SAMPLER_2D;
			if (p_type == "samplerCube") return EUniformType::SAMPLER_CUBE;
			return EUniformType::FLOAT;
		}

		bool IsSamplerType(const std::string& p_type)
		{
			return p_type == "sampler2D" || p_type == "samplerCube";
		}

		std::any DefaultValueFor(Types::EUniformType p_type)
		{
			using namespace Types;
			switch (p_type)
			{
			case EUniformType::BOOL: return std::any{ false };
			case EUniformType::INT: return std::any{ 0 };
			case EUniformType::UNSIGNED_INT: return std::any{ 0 };
			case EUniformType::FLOAT: return std::any{ 0.0f };
			case EUniformType::FLOAT_VEC2: return std::any{ OvMaths::FVector2::Zero };
			case EUniformType::FLOAT_VEC3: return std::any{ OvMaths::FVector3::Zero };
			case EUniformType::FLOAT_VEC4: return std::any{ OvMaths::FVector4::Zero };
			case EUniformType::FLOAT_MAT3:
				return std::any{ OvMaths::FMatrix3(0,0,0, 0,0,0, 0,0,0) };
			case EUniformType::FLOAT_MAT4:
				return std::any{ OvMaths::FMatrix4(
					0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0) };
			case EUniformType::SAMPLER_2D:
			case EUniformType::SAMPLER_CUBE:
				return std::any{ static_cast<Texture*>(nullptr) };
			default:
				return std::any{ 0.0f };
			}
		}

		// std140 layout helpers for the material uniform block
		void Std140Layout(const std::string& p_type, uint32_t& p_align, uint32_t& p_size)
		{
			if (p_type == "bool" || p_type == "int" || p_type == "uint" || p_type == "float")
			{
				p_align = 4; p_size = 4;
			}
			else if (p_type == "vec2")
			{
				p_align = 8; p_size = 8;
			}
			else if (p_type == "vec3")
			{
				p_align = 16; p_size = 12;
			}
			else if (p_type == "vec4")
			{
				p_align = 16; p_size = 16;
			}
			else if (p_type == "mat3")
			{
				p_align = 16; p_size = 48;
			}
			else if (p_type == "mat4")
			{
				p_align = 16; p_size = 64;
			}
			else
			{
				p_align = 4; p_size = 4;
			}
		}

		uint32_t AlignUp(uint32_t p_value, uint32_t p_align)
		{
			return (p_value + p_align - 1) / p_align * p_align;
		}

		struct MaterialBlockMember
		{
			std::string type;
			std::string name;
			uint32_t offset = 0;
		};

		std::vector<MaterialBlockMember> ParseMaterialBlock(const std::string& p_source)
		{
			std::vector<MaterialBlockMember> members;

			const size_t blockPos = p_source.find("uniform MaterialBlock");
			if (blockPos == std::string::npos)
				return members;

			const size_t openBrace = p_source.find('{', blockPos);
			const size_t closeBrace = p_source.find('}', openBrace);
			if (openBrace == std::string::npos || closeBrace == std::string::npos)
				return members;

			const std::string blockBody = p_source.substr(openBrace + 1, closeBrace - openBrace - 1);
			std::istringstream stream(blockBody);
			std::string line;
			while (std::getline(stream, line))
			{
				std::istringstream lineStream(line);
				std::string type, name;
				if (lineStream >> type >> name)
				{
					// Strip trailing ';' from the name
					if (!name.empty() && name.back() == ';')
						name.pop_back();
					if (!name.empty())
						members.push_back({ type, name, 0 });
				}
			}

			uint32_t cursor = 0;
			for (auto& member : members)
			{
				uint32_t align = 4, size = 4;
				Std140Layout(member.type, align, size);
				cursor = AlignUp(cursor, align);
				member.offset = cursor;
				cursor += size;
			}

			return members;
		}

		std::string ReadSpirvString(const uint32_t* p_words, uint32_t p_wordCount)
		{
			std::string result;
			for (uint32_t i = 0; i < p_wordCount; ++i)
			{
				const uint32_t word = p_words[i];
				for (int b = 0; b < 4; ++b)
				{
					const char c = static_cast<char>((word >> (8 * b)) & 0xFF);
					if (c == '\0')
						return result;
					result += c;
				}
			}
			return result;
		}

		struct SpirvReflection
		{
			struct SamplerInfo
			{
				std::string name;
				uint32_t binding = 0;
				uint32_t set = 0;
				Types::EUniformType type = Types::EUniformType::SAMPLER_2D;
			};

			std::vector<SamplerInfo> samplers;
			bool hasMaterialUBO = false;
		};

		SpirvReflection ReflectSpirv(const std::vector<uint32_t>& p_spirv)
		{
			SpirvReflection result;
			if (p_spirv.size() < 5)
				return result;

			std::unordered_map<uint32_t, std::string> names;
			std::unordered_map<uint32_t, uint32_t> descriptorSet;
			std::unordered_map<uint32_t, uint32_t> binding;
			std::unordered_map<uint32_t, uint32_t> imageDim; // image type id -> Dim
			std::unordered_map<uint32_t, uint32_t> sampledImageToImage; // sampled image type id -> image type id
			std::unordered_map<uint32_t, uint32_t> pointerToPointee; // pointer type id -> pointee type id

			const uint32_t* words = p_spirv.data();
			const uint32_t wordCount = static_cast<uint32_t>(p_spirv.size());

			for (uint32_t i = 5; i < wordCount;)
			{
				const uint32_t wordCountOfInstruction = words[i] >> 16;
				const uint32_t opcode = words[i] & 0xFFFF;
				if (wordCountOfInstruction == 0)
					break;

				const uint32_t* operands = words + i + 1;
				const uint32_t operandCount = wordCountOfInstruction - 1;

				switch (opcode)
				{
				case 5: // OpName
					if (operandCount >= 2)
						names[operands[0]] = ReadSpirvString(operands + 1, operandCount - 1);
					break;
				case 71: // OpDecorate
					if (operandCount >= 3)
					{
						if (operands[1] == 33) // Binding
							binding[operands[0]] = operands[2];
						else if (operands[1] == 34) // DescriptorSet
							descriptorSet[operands[0]] = operands[2];
					}
					break;
				case 25: // OpTypeImage
					if (operandCount >= 3)
						imageDim[operands[0]] = operands[2];
					break;
				case 27: // OpTypeSampledImage
					if (operandCount >= 2)
						sampledImageToImage[operands[0]] = operands[1];
					break;
				case 32: // OpTypePointer
					if (operandCount >= 3)
						pointerToPointee[operands[0]] = operands[2];
					break;
				case 59: // OpVariable
					if (operandCount >= 3)
					{
						const uint32_t resultType = operands[0];
						const uint32_t resultId = operands[1];
						const uint32_t storageClass = operands[2];

						auto pointeeIt = pointerToPointee.find(resultType);
						const uint32_t pointeeType = pointeeIt != pointerToPointee.end() ? pointeeIt->second : 0;

						const uint32_t set = descriptorSet.count(resultId) ? descriptorSet[resultId] : 0;
						const bool hasBinding = binding.count(resultId) != 0;
						const uint32_t bind = hasBinding ? binding[resultId] : 0;

						if (storageClass == kStorageClassUniformConstant)
						{
							// Sampled image variable
							auto sampledIt = sampledImageToImage.find(pointeeType);
							if (sampledIt != sampledImageToImage.end())
							{
								SpirvReflection::SamplerInfo info;
								info.name = names.count(resultId) ? names[resultId] : "";
								info.binding = bind;
								info.set = set;

								uint32_t dim = 1; // 2D default
								if (auto dimIt = imageDim.find(sampledIt->second); dimIt != imageDim.end())
									dim = dimIt->second;

								// Dim: 0=1D 1=2D 2=3D 3=Cube 4=Rect 5=Buffer 6=SubpassData
								info.type = (dim == 3) ? Types::EUniformType::SAMPLER_CUBE : Types::EUniformType::SAMPLER_2D;

								if (!info.name.empty())
									result.samplers.push_back(info);
							}
						}
						else if (storageClass == kStorageClassUniform)
						{
							if (set == 0 && bind == 0)
								result.hasMaterialUBO = true;
						}
					}
					break;
				default:
					break;
				}

				i += wordCountOfInstruction;
			}

			return result;
		}

		bool CompileStageToSpirv(
			const std::string& p_source,
			EShLanguage p_stage,
			std::vector<uint32_t>& p_spirv,
			std::string& p_log
		)
		{
			static bool s_initialized = false;
			if (!s_initialized)
			{
				glslang::InitializeProcess();
				s_initialized = true;
			}

			const std::string source = NormalizeVersion(p_source);
			const char* sourcePtr = source.c_str();

			glslang::TShader shader(p_stage);
			shader.setStrings(&sourcePtr, 1);
			shader.setEnvInput(glslang::EShSourceGlsl, p_stage, glslang::EShClientVulkan, 100);
			shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_2);
			shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_5);
			shader.setAutoMapBindings(true);
			shader.setAutoMapLocations(true);

			const EShMessages messages =
				static_cast<EShMessages>(EShMsgDefault | EShMsgSpvRules | EShMsgVulkanRules);

			if (!shader.parse(GetDefaultResources(), 450, false, messages))
			{
				p_log = shader.getInfoLog();
				if (!p_log.empty() && p_log.back() == '\n')
					p_log.pop_back();
				return false;
			}

			glslang::TProgram program;
			program.addShader(&shader);
			if (!program.link(messages))
			{
				p_log = program.getInfoLog();
				if (!p_log.empty() && p_log.back() == '\n')
					p_log.pop_back();
				return false;
			}

			glslang::GlslangToSpv(*program.getIntermediate(p_stage), p_spirv);

			return true;
		}

		VkShaderModule CreateShaderModule(const std::vector<uint32_t>& p_spirv)
		{
			auto* driver = Context::Driver::GetInstance();
			if (!driver || p_spirv.empty())
				return VK_NULL_HANDLE;

			VkShaderModuleCreateInfo info{};
			info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
			info.codeSize = p_spirv.size() * sizeof(uint32_t);
			info.pCode = p_spirv.data();

			VkShaderModule module = VK_NULL_HANDLE;
			if (vkCreateShaderModule(driver->GetVkDevice(), &info, nullptr, &module) != VK_SUCCESS)
				return VK_NULL_HANDLE;
			return module;
		}
	}

	ShaderProgram::ShaderProgram() = default;

	ShaderProgram::~ShaderProgram()
	{
		Destroy();
	}

	void ShaderProgram::Destroy()
	{
		auto* driver = Context::Driver::GetInstance();
		if (!driver || driver->GetVkDevice() == VK_NULL_HANDLE)
			return;

		const auto device = driver->GetVkDevice();

		if (m_pipelineLayout != VK_NULL_HANDLE)
			vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
		if (m_materialSetLayout != VK_NULL_HANDLE)
			vkDestroyDescriptorSetLayout(device, m_materialSetLayout, nullptr);
		if (m_globalSetLayout != VK_NULL_HANDLE)
		{
			// Global layout is owned by the driver; never destroy it here.
			m_globalSetLayout = VK_NULL_HANDLE;
		}
		if (m_vertexModule != VK_NULL_HANDLE)
			vkDestroyShaderModule(device, m_vertexModule, nullptr);
		if (m_fragmentModule != VK_NULL_HANDLE)
			vkDestroyShaderModule(device, m_fragmentModule, nullptr);

		m_pipelineLayout = VK_NULL_HANDLE;
		m_materialSetLayout = VK_NULL_HANDLE;
		m_vertexModule = VK_NULL_HANDLE;
		m_fragmentModule = VK_NULL_HANDLE;
		m_valid = false;
	}

	void ShaderProgram::Compile(
		const std::string& p_vertexSource,
		const std::string& p_fragmentSource,
		const std::string& p_shaderName
	)
	{
		Destroy();
		m_uniforms.clear();
		m_uniformLocations.clear();
		m_materialBindings.clear();
		m_globalBindings.clear();

		(void)p_shaderName;

		std::vector<uint32_t> vertexSpirv;
		std::vector<uint32_t> fragmentSpirv;
		std::string log;

		const bool vertexOk = CompileStageToSpirv(p_vertexSource, EShLangVertex, vertexSpirv, log);
		if (!vertexOk)
			OVLOG_ERROR(std::format("[Shader Compile] Vertex stage failed: {}", log));

		std::string fragmentLog;
		const bool fragmentOk = CompileStageToSpirv(p_fragmentSource, EShLangFragment, fragmentSpirv, fragmentLog);
		if (!fragmentOk)
			OVLOG_ERROR(std::format("[Shader Compile] Fragment stage failed: {}", fragmentLog));

		if (!vertexOk || !fragmentOk)
		{
			m_valid = false;
			return;
		}

		m_spirvVertex = vertexSpirv;
		m_spirvFragment = fragmentSpirv;

		m_vertexModule = CreateShaderModule(vertexSpirv);
		m_fragmentModule = CreateShaderModule(fragmentSpirv);

		if (m_vertexModule == VK_NULL_HANDLE || m_fragmentModule == VK_NULL_HANDLE)
		{
			OVLOG_ERROR("[Shader Compile] Failed to create shader modules");
			m_valid = false;
			return;
		}

		// ---- Reflection ----
		const auto vertexReflection = ReflectSpirv(vertexSpirv);
		const auto fragmentReflection = ReflectSpirv(fragmentSpirv);

		bool hasMaterialUBO = vertexReflection.hasMaterialUBO || fragmentReflection.hasMaterialUBO;

		// Material block members (offsets) from the transformed GLSL sources
		auto blockMembers = ParseMaterialBlock(p_vertexSource);
		if (blockMembers.empty())
			blockMembers = ParseMaterialBlock(p_fragmentSource);

		std::unordered_map<std::string, uint32_t> memberOffsets;
		for (const auto& member : blockMembers)
			memberOffsets.emplace(member.name, member.offset);

		if (!blockMembers.empty())
			hasMaterialUBO = true;

		// Merge samplers from both stages (vertex first)
		std::vector<SpirvReflection::SamplerInfo> samplers;
		for (const auto& sampler : vertexReflection.samplers)
			samplers.push_back(sampler);
		for (const auto& sampler : fragmentReflection.samplers)
		{
			const bool exists = std::any_of(samplers.begin(), samplers.end(),
				[&](const SpirvReflection::SamplerInfo& s) { return s.name == sampler.name; });
			if (!exists)
				samplers.push_back(sampler);
		}
		std::sort(samplers.begin(), samplers.end(),
			[](const SpirvReflection::SamplerInfo& a, const SpirvReflection::SamplerInfo& b) {
				return a.binding < b.binding;
			});

		// ---- Build uniforms list ----
		for (const auto& member : blockMembers)
		{
			const auto type = GlslTypeToUniformType(member.type);
			Data::UniformInfo info;
			info.type = type;
			info.name = member.name;
			info.value = DefaultValueFor(type);
			info.offset = member.offset;
			info.binding = 0;
			m_uniforms.push_back(info);
			m_uniformLocations[member.name] = member.offset;
		}

		for (const auto& sampler : samplers)
		{
			Data::UniformInfo info;
			info.type = sampler.type;
			info.name = sampler.name;
			info.value = DefaultValueFor(sampler.type);
			info.binding = sampler.binding;
			info.offset = 0;
			m_uniforms.push_back(info);
			m_uniformLocations[sampler.name] = sampler.binding;
		}

		// ---- Descriptor set layout (material) ----
		m_materialBindings.clear();
		if (hasMaterialUBO)
		{
			VkDescriptorSetLayoutBinding uboBinding{};
			uboBinding.binding = 0;
			uboBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			uboBinding.descriptorCount = 1;
			uboBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
			m_materialBindings.push_back(uboBinding);
		}
		for (const auto& sampler : samplers)
		{
			if (sampler.set != 0)
				continue;
			VkDescriptorSetLayoutBinding binding{};
			binding.binding = sampler.binding;
			binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			binding.descriptorCount = 1;
			binding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
			m_materialBindings.push_back(binding);
		}

		CreatePipelineLayout();
		m_valid = m_pipelineLayout != VK_NULL_HANDLE;
	}

	void ShaderProgram::CreatePipelineLayout()
	{
		auto* driver = Context::Driver::GetInstance();
		OVASSERT(driver != nullptr, "ShaderProgram compiled without a driver");
		const auto device = driver->GetVkDevice();

		if (!m_materialBindings.empty() || true)
		{
			VkDescriptorSetLayoutCreateInfo layoutInfo{};
			layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
			layoutInfo.bindingCount = static_cast<uint32_t>(m_materialBindings.size());
			layoutInfo.pBindings = m_materialBindings.empty() ? nullptr : m_materialBindings.data();

			OVASSERT(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_materialSetLayout) == VK_SUCCESS,
				"Failed to create material descriptor set layout");
		}

		m_globalSetLayout = driver->GetGlobalSetLayout();

		std::array<VkDescriptorSetLayout, 2> layouts{ m_materialSetLayout, m_globalSetLayout };

		VkPipelineLayoutCreateInfo pipelineInfo{};
		pipelineInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
		pipelineInfo.setLayoutCount = static_cast<uint32_t>(layouts.size());
		pipelineInfo.pSetLayouts = layouts.data();

		OVASSERT(vkCreatePipelineLayout(device, &pipelineInfo, nullptr, &m_pipelineLayout) == VK_SUCCESS,
			"Failed to create pipeline layout");
	}

	bool ShaderProgram::IsValid() const
	{
		return m_valid;
	}

	const std::vector<Data::UniformInfo>& ShaderProgram::GetUniforms() const
	{
		return m_uniforms;
	}

	VkPipelineLayout ShaderProgram::GetPipelineLayout() const
	{
		return m_pipelineLayout;
	}

	VkShaderModule ShaderProgram::GetVertexModule() const
	{
		return m_vertexModule;
	}

	VkShaderModule ShaderProgram::GetFragmentModule() const
	{
		return m_fragmentModule;
	}

	VkDescriptorSetLayout ShaderProgram::GetMaterialSetLayout() const
	{
		return m_materialSetLayout;
	}

	VkDescriptorSetLayout ShaderProgram::GetGlobalSetLayout() const
	{
		return m_globalSetLayout;
	}

	const VkDescriptorSetLayoutBinding* ShaderProgram::GetMaterialBindings() const
	{
		return m_materialBindings.empty() ? nullptr : m_materialBindings.data();
	}

	uint32_t ShaderProgram::GetMaterialBindingCount() const
	{
		return static_cast<uint32_t>(m_materialBindings.size());
	}

	std::optional<Data::UniformInfo> ShaderProgram::GetUniform(const std::string& p_name) const
{
	for (const auto& uniform : m_uniforms)
	{
		if (uniform.name == p_name)
			return uniform;
	}
	return std::nullopt;
}

const std::unordered_map<std::string, uint32_t>& ShaderProgram::GetUniformLocations() const
	{
		return m_uniformLocations;
	}

	std::vector<uint32_t> ShaderProgram::GetSpirv(Types::EShaderType p_type) const
	{
		return p_type == Types::EShaderType::VERTEX ? m_spirvVertex : m_spirvFragment;
	}

	void ShaderProgram::ReflectUniformBinding(uint32_t, const std::string&, const Data::UniformInfo&)
	{
	}
}
