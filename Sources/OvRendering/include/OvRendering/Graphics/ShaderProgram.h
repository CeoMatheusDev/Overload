/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <OvRendering/Data/UniformInfo.h>
#include <OvRendering/Types/EShaderType.h>

namespace OvRendering::Graphics
{
	/**
	* Represents a shader program, used to render objects with custom shaders.
	* @note Vulkan-backed replacement for the former Graphics::ShaderProgram
	* (OpenGL). The GLSL source is compiled to SPIR-V by glslang at load time
	* and wrapped in VkShaderModules. Uniforms and global buffer bindings are
	* reflected from the SPIR-V modules.
	*/
	class ShaderProgram final
	{
	public:
		/**
		* Creates a shader program
		*/
		ShaderProgram();

		/**
		* Destroys the shader program
		*/
		~ShaderProgram();

		ShaderProgram(const ShaderProgram&) = delete;
		ShaderProgram& operator=(const ShaderProgram&) = delete;
		ShaderProgram(ShaderProgram&&) = delete;
		ShaderProgram& operator=(ShaderProgram&&) = delete;

		/**
		* Compiles and links a shader program from shader sources
		* @param p_vertexSource
		* @param p_fragmentSource
		* @param p_shaderName
		*/
		void Compile(
			const std::string& p_vertexSource,
			const std::string& p_fragmentSource,
			const std::string& p_shaderName
		);

		/**
		* Returns true if the program compiled and linked successfully
		*/
		bool IsValid() const;

		/**
		* Returns the list of uniforms reflected from the shader sources
		* @note UBO/SSBO members are excluded (they are uploaded through
		* buffer bindings), mirroring the former OpenGL behaviour.
		*/
		const std::vector<Data::UniformInfo>& GetUniforms() const;

		/**
		* Returns the uniform info by name, if any
		*/
		std::optional<Data::UniformInfo> GetUniform(const std::string& p_name) const;

		/* ------ Vulkan handles (used by the driver) ------ */

		VkPipelineLayout GetPipelineLayout() const;
		VkShaderModule GetVertexModule() const;
		VkShaderModule GetFragmentModule() const;
		VkDescriptorSetLayout GetMaterialSetLayout() const;
		VkDescriptorSetLayout GetGlobalSetLayout() const;
		const VkDescriptorSetLayoutBinding* GetMaterialBindings() const;
		uint32_t GetMaterialBindingCount() const;
		const std::unordered_map<std::string, uint32_t>& GetUniformLocations() const;
		std::vector<uint32_t> GetSpirv(Types::EShaderType p_type) const;

	private:
		void Destroy();
		void CreatePipelineLayout();
		void ReflectUniformBinding(uint32_t p_location, const std::string& p_name, const Data::UniformInfo& p_info);

	private:
		VkShaderModule m_vertexModule = VK_NULL_HANDLE;
		VkShaderModule m_fragmentModule = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_materialSetLayout = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_globalSetLayout = VK_NULL_HANDLE;
		VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
		std::vector<VkDescriptorSetLayoutBinding> m_materialBindings;
		std::vector<VkDescriptorSetLayoutBinding> m_globalBindings;
		std::vector<Data::UniformInfo> m_uniforms;
		std::vector<uint32_t> m_spirvVertex;
		std::vector<uint32_t> m_spirvFragment;
		std::unordered_map<std::string, uint32_t> m_uniformLocations;
		bool m_valid = false;
	};
}
