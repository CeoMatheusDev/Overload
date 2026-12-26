/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <format>
#include <ranges>

#include <cstring>

#include <tracy/Tracy.hpp>

#include <OvMaths/FMatrix3.h>
#include <OvMaths/FMatrix4.h>
#include <OvMaths/FVector2.h>
#include <OvMaths/FVector3.h>
#include <OvMaths/FVector4.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Data/UniformInfo.h>
#include <OvRendering/Utils/Conversions.h>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvRendering/Data/Material.h>
#include <OvRendering/Resources/Texture.h>

#include <OvTools/Utils/OptRef.h>

namespace
{
	template<typename T>
	inline void HashCombine(std::size_t& seed, const T& value)
	{
		// A large odd constant derived from the golden ratio (64-bit variant).
		// It helps distribute bits more uniformly and reduce clustering/collisions.
		constexpr std::size_t kHashCombineConstant = 0x9e3779b97f4a7c15ULL;

		seed ^= std::hash<T>{}(value)
			+ kHashCombineConstant 
			// Bit mixing. They spread entropy from earlier values so order matters
			// and nearby hashes don't collapse into similar outputs.
			+ (seed << 6)
			+ (seed >> 2);
	}

	OvRendering::Data::MaterialPropertyType UniformToPropertyValue(const std::any& p_uniformValue)
	{
		ZoneScoped;

		using namespace OvMaths;

		auto as = [&]<typename T>() -> std::optional<T> {
			return
				p_uniformValue.type() == typeid(T) ?
				std::optional<T>{std::any_cast<T>(p_uniformValue)} :
				std::nullopt;
		};

		if (auto value = as.operator()<bool>()) return *value;
		if (auto value = as.operator()<int>()) return *value;
		if (auto value = as.operator()<float>()) return *value;
		if (auto value = as.operator()<FVector2>()) return *value;
		if (auto value = as.operator()<FVector3>()) return *value;
		if (auto value = as.operator()<FVector4>()) return *value;
		if (auto value = as.operator()<FMatrix3>()) return *value;
		if (auto value = as.operator()<FMatrix4>()) return *value;
		if (auto value = as.operator()<OvRendering::Graphics::Texture*>())
		{
			// If the graphics texture has a value use it as is
			if (*value) return *value;

			// If it's nullptr, default to an empty OvRendering::Resources::Texture*
			return static_cast<OvRendering::Resources::Texture*>(nullptr);
		}
		if (auto value = as.operator()<OvRendering::Resources::Texture*>()) return *value;

		return std::monostate{};
	}

	uint32_t UniformTypeSize(OvRendering::Types::EUniformType p_type)
	{
		using enum OvRendering::Types::EUniformType;
		switch (p_type)
		{
		case BOOL:
		case INT:
		case UNSIGNED_INT:
		case FLOAT:		return 4;
		case FLOAT_VEC2:	return 8;
		case FLOAT_VEC3:	return 12;
		case FLOAT_VEC4:	return 16;
		case FLOAT_MAT3:	return 48;
		case FLOAT_MAT4:	return 64;
		default:			return 0;
		}
	}

	template<typename T>
	std::optional<T> TryGetPropertyValue(const OvRendering::Data::MaterialPropertyType& p_value)
	{
		if (const auto* value = std::get_if<T>(&p_value))
			return *value;
		return std::nullopt;
	}

}

OvRendering::Data::Material::Material(OvRendering::Resources::Shader* p_shader)
{
	SetShader(p_shader);
}

void OvRendering::Data::Material::SetShader(OvRendering::Resources::Shader* p_shader)
{
	m_shader = p_shader;

	if (m_shader)
	{
		m_properties.clear();
		UpdateProperties();
	}
	else
	{
		m_properties.clear();
		InvalidatePropertySignature();
	}
}

OvTools::Utils::OptRef<OvRendering::Graphics::ShaderProgram> OvRendering::Data::Material::GetVariant(
	std::optional<const std::string_view> p_pass,
	OvTools::Utils::OptRef<const Data::FeatureSet> p_override
) const
{
	if (m_shader)
	{
		return m_shader->GetVariant(
			p_pass,
			p_override.value_or(m_features)
		);
	}
	
	return std::nullopt;
}

void OvRendering::Data::Material::UpdateProperties()
{
	InvalidatePropertySignature();

	// Collect all uniform names currently used by the shader
	std::unordered_set<std::string> usedUniforms;

	auto variants_view = m_shader->GetVariants()
		| std::views::values
		| std::views::join
		| std::views::values;

	for (const auto& variant : variants_view)
	{
		for (const auto& uniformInfo : variant->GetUniforms())
		{
			const auto& name = uniformInfo.name;
			usedUniforms.insert(name);

			if (!m_properties.contains(name))
			{
				const auto defaultValue = UniformToPropertyValue(uniformInfo.value);
				m_properties.emplace(name, MaterialProperty{
					.value = defaultValue,
					.defaultValue = defaultValue,
					.singleUse = false
				});
			}
		}
	}

	std::erase_if(m_properties, [&usedUniforms](const auto& property) {
		return !usedUniforms.contains(property.first);
	});
}

OvRendering::Data::MaterialSignatureSet OvRendering::Data::Material::Bind(
	std::optional<const std::string_view> p_pass,
	OvTools::Utils::OptRef<const Data::FeatureSet> p_featureSetOverride,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube,
	std::optional<MaterialSignatureSet> p_previousMaterialSignature
)
{
	ZoneScoped;

	OVASSERT(IsValid(), "Attempting to bind an invalid material.");

	auto& program = m_shader->GetVariant(
		p_pass,
		p_featureSetOverride.value_or(m_features)
	);

	const auto signature = CalculateSignature(
		program,
		p_emptyTexture2D,
		p_emptyTextureCube
	);

	// Ensure the Vulkan descriptor state for this program and activate it
	// on the driver (used by the next Driver::Draw call).
	auto& programState = EnsureProgramState(program, p_emptyTexture2D, p_emptyTextureCube);

	if (auto* driver = Context::Driver::GetInstance())
	{
		const uint32_t slot = driver->GetCurrentFrameIndex();
		driver->SetActiveProgram(&program, programState.descriptorSets[slot]);
	}

	m_programInUse = program;

	(void)p_previousMaterialSignature;
	return signature;
}

OvRendering::Graphics::Texture* OvRendering::Data::Material::ResolvePropertyTexture(const MaterialPropertyType& p_value) const
{
	if (const auto* textureHandle = std::get_if<Graphics::Texture*>(&p_value))
		return *textureHandle;

	if (const auto* texture = std::get_if<OvRendering::Resources::Texture*>(&p_value))
	{
		if (*texture != nullptr)
			return &(*texture)->GetTexture();
	}

	return nullptr;
}

OvRendering::Data::Material::MaterialProgramState& OvRendering::Data::Material::EnsureProgramState(
	Graphics::ShaderProgram& p_program,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube
)
{
	auto it = m_programStates.find(&p_program);
	if (it == m_programStates.end())
		it = m_programStates.emplace(&p_program, std::make_unique<MaterialProgramState>()).first;

	auto& state = *it->second;

	auto* driver = Context::Driver::GetInstance();
	OVASSERT(driver != nullptr, "Material used without a driver");

	const uint32_t slot = driver->GetCurrentFrameIndex();

	if (!state.initialized)
	{
		state.uniformsByName.clear();

		uint32_t uboSize = 16;
		for (const auto& uniform : p_program.GetUniforms())
		{
			state.uniformsByName.emplace(uniform.name, &uniform);
			if (!uniform.IsSampler())
				uboSize = std::max(uboSize, uniform.offset + UniformTypeSize(uniform.type));
		}
		// std140 blocks are 16-byte aligned
		state.uboSize = (uboSize + 15) / 16 * 16;

		for (uint32_t i = 0; i < 2; ++i)
		{
			state.uniformBuffers[i].Allocate(state.uboSize);

			if (p_program.GetMaterialSetLayout() != VK_NULL_HANDLE)
			{
				VkDescriptorSetLayout layout = p_program.GetMaterialSetLayout();
				VkDescriptorSetAllocateInfo allocInfo{};
				allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
				allocInfo.descriptorPool = driver->GetDescriptorPool();
				allocInfo.descriptorSetCount = 1;
				allocInfo.pSetLayouts = &layout;

				if (vkAllocateDescriptorSets(driver->GetVkDevice(), &allocInfo, &state.descriptorSets[i]) != VK_SUCCESS)
				{
					OVLOG_WARNING("Failed to allocate material descriptor set");
					state.descriptorSets[i] = VK_NULL_HANDLE;
				}
			}
			state.descriptorDirty[i] = true;
			state.boundTextures[i].clear();
		}

		state.initialized = true;
	}

	// Refresh the current slot's descriptor set if the bound textures changed
	std::vector<Graphics::Texture*> currentTextures;
	std::vector<VkWriteDescriptorSet> writes;
	std::vector<VkDescriptorImageInfo> imageInfos;
	std::vector<VkDescriptorBufferInfo> bufferInfos;

	const bool hasMaterialUBO = p_program.GetMaterialBindingCount() > 0 &&
		p_program.GetMaterialBindings()[0].binding == 0 &&
		p_program.GetMaterialBindings()[0].descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

	if (hasMaterialUBO)
	{
		VkDescriptorBufferInfo bufferInfo{};
		bufferInfo.buffer = state.uniformBuffers[slot].GetVkBuffer();
		bufferInfo.offset = 0;
		bufferInfo.range = state.uboSize;
		bufferInfos.push_back(bufferInfo);

		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = state.descriptorSets[slot];
		write.dstBinding = 0;
		write.dstArrayElement = 0;
		write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		write.descriptorCount = 1;
		write.pBufferInfo = &bufferInfos.back();
		writes.push_back(write);
	}

	for (const auto& uniform : p_program.GetUniforms())
	{
		if (!uniform.IsSampler())
			continue;

		Graphics::Texture* texture = nullptr;
		if (auto property = GetProperty(uniform.name))
			texture = ResolvePropertyTexture(property.value().value);

		if (!texture)
			texture = uniform.type == Types::EUniformType::SAMPLER_CUBE ? p_emptyTextureCube : p_emptyTexture2D;

		currentTextures.push_back(texture);

		if (!texture || !texture->IsValid() || texture->GetVkImageView() == VK_NULL_HANDLE)
			continue;

		// Sampling requires SHADER_READ_ONLY_OPTIMAL
		if (texture->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
		{
			if (VkCommandBuffer cmd = driver->GetCommandBuffer())
			{
				texture->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
					OvRendering::Utils::GetFormatAspectMask(texture->GetVkFormat()));
			}
		}

		VkDescriptorImageInfo imageInfo{};
		imageInfo.sampler = texture->GetVkSampler();
		imageInfo.imageView = texture->GetVkImageView();
		imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		imageInfos.push_back(imageInfo);

		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = state.descriptorSets[slot];
		write.dstBinding = uniform.binding;
		write.dstArrayElement = 0;
		write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		write.descriptorCount = 1;
		write.pImageInfo = &imageInfos.back();
		writes.push_back(write);
	}

	const bool texturesChanged = currentTextures != state.boundTextures[slot];
	if ((state.descriptorDirty[slot] || texturesChanged) && !writes.empty() &&
		state.descriptorSets[slot] != VK_NULL_HANDLE)
	{
		// Writes reference imageInfos/bufferInfos by pointer into vectors that may
		// reallocate during push_back; rebuild pImageInfo/pBufferInfo pointers first.
		size_t bufferInfoIndex = 0;
		size_t imageInfoIndex = 0;
		for (auto& write : writes)
		{
			if (write.descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
				write.pBufferInfo = &bufferInfos[bufferInfoIndex++];
			else if (write.descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
				write.pImageInfo = &imageInfos[imageInfoIndex++];
		}
		vkUpdateDescriptorSets(driver->GetVkDevice(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
		state.descriptorDirty[slot] = false;
		state.boundTextures[slot] = currentTextures;
	}

	return state;
}

void OvRendering::Data::Material::UploadProperties(
	bool uploadStableProperties,
	bool uploadSingleUseProperties,
	Graphics::Texture* /*p_emptyTexture2D*/,
	Graphics::Texture* /*p_emptyTextureCube*/
)
{
	ZoneScoped;

	OVASSERT(m_programInUse.has_value(), "Cannot upload properties before binding");

	using namespace OvMaths;
	using namespace Types;

	auto& program = m_programInUse.value();

	auto stateIt = m_programStates.find(&program);
	if (stateIt == m_programStates.end())
		return;
	auto& state = *stateIt->second;

	auto* driver = Context::Driver::GetInstance();
	OVASSERT(driver != nullptr, "Material used without a driver");
	const uint32_t slot = driver->GetCurrentFrameIndex();

	// CPU staging buffer for the whole material UBO, seeded from the shadow
	// copy so properties not touched by this upload keep their previous values.
	if (state.shadowData.size() != state.uboSize)
		state.shadowData.assign(state.uboSize, 0);
	std::vector<uint8_t> uboData = state.shadowData;

	auto writeBytes = [&](uint32_t p_offset, const void* p_data, uint32_t p_size) {
		if (p_offset + p_size <= uboData.size() && p_data)
			std::memcpy(uboData.data() + p_offset, p_data, p_size);
	};

	for (auto& [name, prop] : m_properties)
	{
		if (!uploadStableProperties && !prop.singleUse) continue;
		if (!uploadSingleUseProperties && prop.singleUse) continue;

		const auto uniformIt = state.uniformsByName.find(name);
		if (uniformIt == state.uniformsByName.end())
			continue; // Skip: current program isn't using this uniform

		const auto& uniformInfo = *uniformIt->second;
		auto& value = prop.value;
		const uint32_t offset = uniformInfo.offset;

		switch (uniformInfo.type)
		{
		case EUniformType::BOOL:
			if (auto v = TryGetPropertyValue<bool>(value))
			{
				const uint32_t bits = *v ? 1u : 0u;
				writeBytes(offset, &bits, 4);
			}
			break;
		case EUniformType::INT:
		case EUniformType::UNSIGNED_INT:
			if (auto v = TryGetPropertyValue<int>(value))
			{
				const int32_t bits = *v;
				writeBytes(offset, &bits, 4);
			}
			break;
		case EUniformType::FLOAT:
			if (auto v = TryGetPropertyValue<float>(value))
				writeBytes(offset, &*v, 4);
			break;
		case EUniformType::FLOAT_VEC2:
			if (auto v = TryGetPropertyValue<FVector2>(value))
				writeBytes(offset, &v->x, 8);
			break;
		case EUniformType::FLOAT_VEC3:
			if (auto v = TryGetPropertyValue<FVector3>(value))
				writeBytes(offset, &v->x, 12);
			break;
		case EUniformType::FLOAT_VEC4:
			if (auto v = TryGetPropertyValue<FVector4>(value))
				writeBytes(offset, &v->x, 16);
			break;
		case EUniformType::FLOAT_MAT3:
			if (auto v = TryGetPropertyValue<FMatrix3>(value))
			{
				auto t = FMatrix3::Transpose(*v);
				// Column-major into std140 columns (stride 16)
				for (uint32_t col = 0; col < 3; ++col)
				{
					const float column[3] = { t(0, col), t(1, col), t(2, col) };
					writeBytes(offset + col * 16, column, 12);
				}
			}
			break;
		case EUniformType::FLOAT_MAT4:
			if (auto v = TryGetPropertyValue<FMatrix4>(value))
			{
				auto t = FMatrix4::Transpose(*v);
				float elements[16];
				for (uint32_t col = 0; col < 4; ++col)
					for (uint32_t row = 0; row < 4; ++row)
						elements[col * 4 + row] = t(row, col);
				writeBytes(offset, elements, 64);
			}
			break;
		default:
			break; // Samplers are bound through descriptor sets (see EnsureProgramState)
		}

		if (prop.singleUse)
		{
			value = prop.defaultValue;
		}
	}

	state.shadowData = uboData;
	state.uniformBuffers[slot].Upload(uboData.data());
}

void OvRendering::Data::Material::Unbind(bool p_resetBoundProgram)
{
	ZoneScoped;

	OVASSERT(IsValid(), "Attempting to unbind an invalid material.");
	OVASSERT(m_programInUse.has_value(), "Attempting to unbind a material that hasn't been bound");

	// Vulkan: programs are not bound statefully; nothing to reset.
	(void)p_resetBoundProgram;

	m_programInUse.reset();
}

bool OvRendering::Data::Material::HasProperty(const std::string& p_name) const
{
	OVASSERT(IsValid(), "Attempting to call HasProperty on an invalid material.");
	return m_properties.contains(p_name);
}

void OvRendering::Data::Material::SetProperty(const std::string p_name, const MaterialPropertyType& p_value, bool p_singleUse)
{
	OVASSERT(IsValid(), "Attempting to SetProperty on an invalid material.");
	OVASSERT(HasProperty(p_name), "Attempting to SetProperty on a non-existing property.");

	m_properties[p_name].value = p_value;
	m_properties[p_name].singleUse = p_singleUse;

	if (p_singleUse)
	{
		++m_singleUsePropertySignatureVersion;
	}
	else
	{
		++m_stablePropertySignatureVersion;
	}
}

bool OvRendering::Data::Material::TrySetProperty(const std::string& p_name, const MaterialPropertyType& p_value, bool p_singleUse)
{
	if (HasProperty(p_name))
	{
		SetProperty(p_name, p_value, p_singleUse);
		return true;
	}

	return false;
}

OvTools::Utils::OptRef<const OvRendering::Data::MaterialProperty> OvRendering::Data::Material::GetProperty(const std::string p_key) const
{
	OVASSERT(IsValid(), "Attempting to GetProperty on an invalid material.");

	if (m_properties.find(p_key) != m_properties.end())
	{
		return m_properties.at(p_key);
	}

	return std::nullopt;
}

OvRendering::Resources::Shader*& OvRendering::Data::Material::GetShader()
{
	return m_shader;
}

bool OvRendering::Data::Material::HasShader() const
{
	return m_shader;
}

bool OvRendering::Data::Material::IsValid() const
{
	return HasShader();
}

void OvRendering::Data::Material::SetOrthographicSupport(bool p_supportOrthographic)
{
	m_supportOrthographic = p_supportOrthographic;
}

void OvRendering::Data::Material::SetPerspectiveSupport(bool p_supportPerspective)
{
	m_supportPerspective = p_supportPerspective;
}

void OvRendering::Data::Material::SetDrawOrder(int p_order)
{
	m_drawOrder = p_order;
}

void OvRendering::Data::Material::SetBlendable(bool p_transparent)
{
	m_blendable = p_transparent;
}

void OvRendering::Data::Material::SetUserInterface(bool p_userInterface)
{
	m_userInterface = p_userInterface;
}

void OvRendering::Data::Material::SetBackfaceCulling(bool p_backfaceCulling)
{
	m_backfaceCulling = p_backfaceCulling;
}

void OvRendering::Data::Material::SetFrontfaceCulling(bool p_frontfaceCulling)
{
	m_frontfaceCulling = p_frontfaceCulling;
}

void OvRendering::Data::Material::SetDepthTest(bool p_depthTest)
{
	m_depthTest = p_depthTest;
}

void OvRendering::Data::Material::SetDepthWriting(bool p_depthWriting)
{
	m_depthWriting = p_depthWriting;
}

void OvRendering::Data::Material::SetColorWriting(bool p_colorWriting)
{
	m_colorWriting = p_colorWriting;
}

void OvRendering::Data::Material::SetCastShadows(bool p_castShadows)
{
	m_castShadows = p_castShadows;
}

void OvRendering::Data::Material::SetReceiveShadows(bool p_receiveShadows)
{
	m_receiveShadows = p_receiveShadows;
}

void OvRendering::Data::Material::SetCapturedByReflectionProbes(bool p_capturedByReflectionProbes)
{
	m_capturedByReflectionProbes = p_capturedByReflectionProbes;
}

void OvRendering::Data::Material::SetReceiveReflections(bool p_receiveReflections)
{
	m_receiveReflections = p_receiveReflections;
}

void OvRendering::Data::Material::SetGPUInstances(int p_instances)
{
	m_gpuInstances = p_instances;
}

int OvRendering::Data::Material::GetDrawOrder() const
{
	return m_drawOrder;
}

bool OvRendering::Data::Material::IsBlendable() const
{
	return m_blendable;
}

bool OvRendering::Data::Material::IsUserInterface() const
{
	return m_userInterface;
}

bool OvRendering::Data::Material::HasBackfaceCulling() const
{
	return m_backfaceCulling;
}

bool OvRendering::Data::Material::HasFrontfaceCulling() const
{
	return m_frontfaceCulling;
}

bool OvRendering::Data::Material::HasDepthTest() const
{
	return m_depthTest;
}

bool OvRendering::Data::Material::HasDepthWriting() const
{
	return m_depthWriting;
}

bool OvRendering::Data::Material::HasColorWriting() const
{
	return m_colorWriting;
}

bool OvRendering::Data::Material::IsShadowCaster() const
{
	return m_castShadows;
}

bool OvRendering::Data::Material::IsShadowReceiver() const
{
	return m_receiveShadows;
}

bool OvRendering::Data::Material::IsCapturedByReflectionProbes() const
{
	return m_capturedByReflectionProbes;
}

bool OvRendering::Data::Material::IsReflectionReceiver() const
{
	return m_receiveReflections;
}

int OvRendering::Data::Material::GetGPUInstances() const
{
	return m_gpuInstances;
}

const OvRendering::Data::StateMask OvRendering::Data::Material::GenerateStateMask() const
{
	StateMask stateMask;
	stateMask.depthWriting = m_depthWriting;
	stateMask.colorWriting = m_colorWriting;
	stateMask.blendable = m_blendable;
	stateMask.depthTest = m_depthTest;
	stateMask.frontfaceCulling = m_frontfaceCulling;
	stateMask.backfaceCulling = m_backfaceCulling;
	return stateMask;
}

OvRendering::Data::Material::PropertyMap& OvRendering::Data::Material::GetProperties()
{
	return m_properties;
}

OvRendering::Data::FeatureSet& OvRendering::Data::Material::GetFeatures()
{
	return m_features;
}

void OvRendering::Data::Material::SetFeatures(const Data::FeatureSet& p_features)
{
	m_features = p_features;
}

void OvRendering::Data::Material::AddFeature(const std::string& p_feature)
{
	m_features.insert(p_feature);
}

void OvRendering::Data::Material::RemoveFeature(const std::string& p_feature)
{
	m_features.erase(p_feature);
}

bool OvRendering::Data::Material::HasFeature(const std::string& p_feature) const
{
	return m_features.contains(p_feature);
}

bool OvRendering::Data::Material::SupportsFeature(const std::string& p_feature) const
{
	return m_shader &&
		(m_shader->GetFeatures().contains(p_feature) ||
		 m_shader->GetEngineFeatures().contains(p_feature));
}

bool OvRendering::Data::Material::HasPass(const std::string& p_pass) const
{
	return m_shader->GetPasses().contains(p_pass);
}

bool OvRendering::Data::Material::SupportsOrthographic() const
{
	return m_supportOrthographic;
}

bool OvRendering::Data::Material::SupportsPerspective() const
{
	return m_supportPerspective;
}

bool OvRendering::Data::Material::SupportsProjectionMode(OvRendering::Settings::EProjectionMode p_projectionMode) const
{
	using enum OvRendering::Settings::EProjectionMode;

	switch (p_projectionMode)
	{
	case ORTHOGRAPHIC: return SupportsOrthographic();
	case PERSPECTIVE: return SupportsPerspective();
	}

	return true;
}

void OvRendering::Data::Material::InvalidatePropertySignature()
{
	++m_stablePropertySignatureVersion;
	++m_singleUsePropertySignatureVersion;
}

OvRendering::Data::MaterialSignatureSet OvRendering::Data::Material::CalculateSignature(
	Graphics::ShaderProgram& p_selectedProgram,
	Graphics::Texture* p_emptyTexture2D,
	Graphics::Texture* p_emptyTextureCube
)
{
	ZoneScoped;

	MaterialSignatureSet signature;

	// Bind
	HashCombine(signature.bindSignature, this);
	HashCombine(signature.bindSignature, &p_selectedProgram);

	// Stable Properties
	signature.stablePropertySignature = signature.bindSignature;
	HashCombine(signature.stablePropertySignature, m_stablePropertySignatureVersion);
	HashCombine(signature.stablePropertySignature, p_emptyTexture2D);
	HashCombine(signature.stablePropertySignature, p_emptyTextureCube);

	// Single Use Properties
	signature.singleUsePropertySignature = signature.bindSignature;
	HashCombine(signature.singleUsePropertySignature, m_singleUsePropertySignatureVersion);
	HashCombine(signature.singleUsePropertySignature, p_emptyTexture2D);
	HashCombine(signature.singleUsePropertySignature, p_emptyTextureCube);

	return signature;
}
