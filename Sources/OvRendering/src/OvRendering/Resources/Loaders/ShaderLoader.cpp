/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <deque>
#include <filesystem>
#include <format>
#include <fstream>
#include <numeric>
#include <optional>
#include <ranges>
#include <span>
#include <sstream>
#include <unordered_set>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvRendering/Graphics/ShaderProgram.h>
#include <OvRendering/Types/EShaderType.h>
#include <OvRendering/Resources/Loaders/ShaderLoader.h>
#include <OvRendering/Resources/Shader.h>
#include <OvRendering/Utils/ShaderUtil.h>

namespace
{
	using namespace OvRendering;

	namespace Grammar
	{
		constexpr std::string_view kPassToken = "#pass";
		constexpr std::string_view kFeatureToken = "#feature";
		constexpr std::string_view kEngineFeatureToken = "#engine_feature";
		constexpr std::string_view kVertexShaderToken = "#shader vertex";
		constexpr std::string_view kFragmentShaderToken = "#shader fragment";
		constexpr std::string_view kIncludeToken = "#include";
		constexpr std::string_view kDefineToken = "#define";
		constexpr std::string_view kVersionToken = "#version";
	}

	struct ShaderInputInfo
	{
		std::string path;
		std::string name;
	};

	OvRendering::Resources::Loaders::ShaderLoader::LoggingSettings __LOGGING_SETTINGS{
		.summary = false,
		.linkingErrors = true,
		.linkingSuccess = false,
		.compilationErrors = true,
		.compilationSuccess = false,
	};

	struct ShaderLoadResult
	{
		const ShaderInputInfo inputInfo;
		const std::string source;
	};

	struct ShaderParseResult
	{
		const ShaderInputInfo inputInfo;
		const std::string vertexShader;
		const std::string fragmentShader;
		const std::unordered_set<std::string> passes;
		const OvRendering::Data::FeatureSet userFeatures;
		const OvRendering::Data::FeatureSet engineFeatures;
	};

	struct ShaderAssembleResult
	{
		const ShaderInputInfo inputInfo;
		const uint32_t failures; // How many variants failed to compile
		OvRendering::Resources::Shader::Variants variants;
		OvRendering::Data::FeatureSet engineFeatures;
	};

	struct ShaderStageDesc
	{
		const std::string source;
		const Types::EShaderType type;
	};

	struct ProcessedShaderStage
	{
		const std::string source;
	
	};

	std::string Trim(const std::string_view p_str)
	{
		auto view =
			p_str |
			std::views::drop_while(isspace) |
			std::views::reverse |
			std::views::drop_while(isspace) |
			std::views::reverse;

		return std::string{ view.begin(), view.end() };
	}

	std::string FeatureSetToString(const OvRendering::Data::FeatureSet& features)
	{
		if (!features.empty())
		{
			return std::format("({})", std::accumulate(
				std::next(features.begin()), features.end(), *features.begin(),
				[](const auto& a, const auto& b) {
					return std::format("{}|{}", a, b);
				}
			));
		}

		return std::string{};
	}

	std::string AddDefinesToShaderCode(
		const std::string& shaderCode,
		const std::unordered_set<std::string_view> defines
	)
	{
		if (defines.empty())
		{
			return shaderCode;
		}

		// Create the defines string once
		std::string definesStr;
		for (const auto& define : defines)
		{
			if (!define.empty())
			{
				definesStr += std::format("{} {}\n", Grammar::kDefineToken, define);
			}
		}

		// Find insertion point after version directive if it exists
		const size_t versionPos = shaderCode.find(Grammar::kVersionToken);
		if (versionPos == std::string::npos)
		{
			// No version directive, prepend defines
			return definesStr + shaderCode;
		}

		// Find end of version line
		const size_t endOfLine = shaderCode.find('\n', versionPos);
		if (endOfLine == std::string::npos)
		{
			// Version directive is on the last line (unusual case)
			return shaderCode + "\n" + definesStr;
		}

		// Insert defines after version line
		std::string result = shaderCode;
		result.insert(endOfLine + 1, definesStr);
		return result;
	}

	struct UniformDecl
	{
		std::string type;
		std::string name;
		bool isSampler = false;
	};

	bool IsMaterialUniformType(const std::string& p_type)
	{
		return p_type == "bool" || p_type == "int" || p_type == "uint" || p_type == "float" ||
			p_type == "vec2" || p_type == "vec3" || p_type == "vec4" ||
			p_type == "mat3" || p_type == "mat4";
	}

	bool IsSamplerUniformType(const std::string& p_type)
	{
		return p_type == "sampler2D" || p_type == "samplerCube";
	}

	// Parses a line expected to look like: uniform <type> <name> [= ...];
	// Returns true and fills p_decl when the line is a simple uniform declaration.
	bool ParseUniformDecl(const std::string& p_line, UniformDecl& p_decl)
	{
		const std::string trimmed = Trim(p_line);
		if (!trimmed.starts_with("uniform "))
			return false;
		if (trimmed.find('{') != std::string::npos)
			return false;

		std::istringstream stream(trimmed);
		std::string keyword, type, name;
		if (!(stream >> keyword >> type >> name))
			return false;

		if (!IsMaterialUniformType(type) && !IsSamplerUniformType(type))
			return false;

		// Strip trailing ';' and array brackets from the name
		while (!name.empty() && (name.back() == ';' || name.back() == '['))
			name.pop_back();
		const size_t bracket = name.find('[');
		if (bracket != std::string::npos)
			name = name.substr(0, bracket);
		if (name.empty())
			return false;

		p_decl = UniformDecl{ type, name, IsSamplerUniformType(type) };
		return true;
	}

	std::vector<UniformDecl> CollectUniformDecls(const std::string& p_source)
	{
		std::vector<UniformDecl> decls;
		std::istringstream stream(p_source);
		std::string line;
		while (std::getline(stream, line))
		{
			UniformDecl decl;
			if (ParseUniformDecl(line, decl))
				decls.push_back(decl);
		}
		return decls;
	}

	std::string ReplaceAll(std::string p_source, const std::string& p_from, const std::string& p_to)
	{
		size_t pos = 0;
		while ((pos = p_source.find(p_from, pos)) != std::string::npos)
		{
			p_source.replace(pos, p_from.size(), p_to);
			pos += p_to.size();
		}
		return p_source;
	}

	/**
	* Transforms OpenGL-style GLSL sources into Vulkan GLSL:
	* - Plain uniforms are merged into a single std140 MaterialBlock (set 0, binding 0)
	* - Samplers receive explicit bindings (set 0, starting at 1)
	* - Engine buffers move to set 1 with remapped bindings
	*   (EngineUBO 0, ReflectionUBO 1, LightsSSBO 8, SkinningSSBO 9)
	*/
	std::pair<std::string, std::string> TransformShaderSourcesForVulkan(
		const std::string& p_vertexSource,
		const std::string& p_fragmentSource
	)
	{
		const auto vertexDecls = CollectUniformDecls(p_vertexSource);
		const auto fragmentDecls = CollectUniformDecls(p_fragmentSource);

		// Union of declarations: vertex first, then fragment-only ones
		std::vector<UniformDecl> unionDecls = vertexDecls;
		for (const auto& decl : fragmentDecls)
		{
			const bool exists = std::any_of(unionDecls.begin(), unionDecls.end(),
				[&](const UniformDecl& d) { return d.name == decl.name; });
			if (!exists)
				unionDecls.push_back(decl);
		}

		// Sampler bindings (binding 0 is reserved for the material UBO)
		std::unordered_map<std::string, uint32_t> samplerBindings;
		uint32_t nextSamplerBinding = 1;
		for (const auto& decl : unionDecls)
		{
			if (decl.isSampler && !samplerBindings.contains(decl.name))
				samplerBindings[decl.name] = nextSamplerBinding++;
		}

		// Material block text (identical in both stages)
		std::string materialBlock;
		bool hasMaterialUniforms = false;
		for (const auto& decl : unionDecls)
		{
			if (!decl.isSampler)
			{
				hasMaterialUniforms = true;
				break;
			}
		}
		if (hasMaterialUniforms)
		{
			materialBlock = "layout(std140, set = 0, binding = 0) uniform MaterialBlock\n{\n";
			for (const auto& decl : unionDecls)
			{
				if (!decl.isSampler)
					materialBlock += std::format("\t{} {};\n", decl.type, decl.name);
			}
			materialBlock += "};\n";
		}

		auto processSource = [&](const std::string& p_source) {
			std::string result;
			std::istringstream stream(p_source);
			std::string line;
			bool blockInjected = false;

			auto appendBlockAfterVersion = [&]() {
				if (!materialBlock.empty() && !blockInjected)
				{
					result += materialBlock;
					blockInjected = true;
				}
			};

			while (std::getline(stream, line))
			{
				UniformDecl decl;
				if (ParseUniformDecl(line, decl))
				{
					if (decl.isSampler)
					{
						const uint32_t binding = samplerBindings[decl.name];
						result += std::format("layout(set = 0, binding = {}) uniform {} {};\n", binding, decl.type, decl.name);
					}
					else
					{
						if (!blockInjected)
						{
							result += materialBlock;
							blockInjected = true;
						}
						// Other material uniform declarations are dropped (now in the block)
					}
					continue;
				}

				result += line + "\n";

				if (Trim(line).starts_with("#version") && !blockInjected)
				{
					// If this stage declares no material uniform at all, the block
					// must still be injected (after the version line) so both stages
					// share the exact same block definition. We cannot know yet
					// whether a declaration follows, so defer: check remaining source.
					// Simpler: inject here only when the stage has no material uniform.
					bool stageHasMaterialUniform = false;
					for (const auto& d : CollectUniformDecls(p_source))
					{
						if (!d.isSampler)
						{
							stageHasMaterialUniform = true;
							break;
						}
					}
					if (!stageHasMaterialUniform)
						appendBlockAfterVersion();
				}
			}

			return result;
		};

		std::string vertexResult = processSource(p_vertexSource);
		std::string fragmentResult = processSource(p_fragmentSource);

		// Engine buffers -> set 1 with fixed bindings
		auto remapBuffers = [](std::string p_source) {
			p_source = ReplaceAll(std::move(p_source),
				"layout (std140, binding = 0) uniform EngineUBO",
				"layout (std140, set = 1, binding = 0) uniform EngineUBO");
			p_source = ReplaceAll(std::move(p_source),
				"layout(std140, binding = 0) uniform EngineUBO",
				"layout(std140, set = 1, binding = 0) uniform EngineUBO");
			p_source = ReplaceAll(std::move(p_source),
				"layout (std140, binding = 1) uniform ReflectionUBO",
				"layout (std140, set = 1, binding = 1) uniform ReflectionUBO");
			p_source = ReplaceAll(std::move(p_source),
				"layout(std140, binding = 1) uniform ReflectionUBO",
				"layout(std140, set = 1, binding = 1) uniform ReflectionUBO");
			p_source = ReplaceAll(std::move(p_source),
				"layout(std430, binding = 0) buffer LightSSBO",
				"layout(std430, set = 1, binding = 8) buffer LightSSBO");
			p_source = ReplaceAll(std::move(p_source),
				"layout(std430, binding = 1) buffer SkinningSSBO",
				"layout(std430, set = 1, binding = 9) buffer SkinningSSBO");
			return p_source;
		};

		vertexResult = remapBuffers(std::move(vertexResult));
		fragmentResult = remapBuffers(std::move(fragmentResult));

		return { std::move(vertexResult), std::move(fragmentResult) };
	}

	std::unique_ptr<Graphics::ShaderProgram> CreateProgram(
		const ShaderInputInfo& p_shaderInputInfo,
		std::span<const ShaderStageDesc> p_stages,
		const std::string_view p_pass,
		const OvRendering::Data::FeatureSet& p_features,
		bool p_disableLogging = false
	)
	{
		std::string vertexSource;
		std::string fragmentSource;

		for (const auto& stageInput : p_stages)
		{
			std::unordered_set<std::string_view> defines(p_features.begin(), p_features.end());
			defines.insert(p_pass);
			const auto source = AddDefinesToShaderCode(stageInput.source, defines);

			if (__LOGGING_SETTINGS.compilationSuccess && !p_disableLogging)
			{
				OVLOG_INFO(std::format(
					"[Shader Compile] {}/{}<{}>{}: Compilation successful.",
					p_shaderInputInfo.name,
					OvRendering::Utils::GetShaderTypeName(stageInput.type),
					p_pass,
					FeatureSetToString(p_features)
				));
			}

			if (stageInput.type == Types::EShaderType::VERTEX)
				vertexSource = source;
			else if (stageInput.type == Types::EShaderType::FRAGMENT)
				fragmentSource = source;
		}

		auto [transformedVertex, transformedFragment] = TransformShaderSourcesForVulkan(vertexSource, fragmentSource);

		auto program = std::make_unique<Graphics::ShaderProgram>();
		program->Compile(transformedVertex, transformedFragment, p_shaderInputInfo.name);

		if (!program->IsValid())
		{
			if (__LOGGING_SETTINGS.linkingErrors && !p_disableLogging)
			{
				OVLOG_ERROR(std::format(
					"[Shader Linking] {}{}: Compilation/linking failed (see above).",
					p_shaderInputInfo.name,
					FeatureSetToString(p_features)
				));
			}
			return nullptr;
		}

		if (__LOGGING_SETTINGS.linkingSuccess && !p_disableLogging)
		{
			OVLOG_INFO(std::format(
				"[Shader Linking] {}<{}>{}: Linking successful.",
				p_shaderInputInfo.name,
				p_pass,
				FeatureSetToString(p_features)
			));
		}

		return program;
	}

	std::unique_ptr<Graphics::ShaderProgram> CreateDefaultProgram()
	{
		const std::string vertex = R"(
#version 450 core

layout(location = 0) in vec3 geo_Pos;

void main()
{
	gl_Position = vec4(geo_Pos, 1.0);
}
)";

		const std::string fragment = R"(
#version 450 core

out vec4 FragColor;

void main()
{
	FragColor = vec4(1.0, 0.0, 1.0, 1.0);
}
)";

		auto shaders = std::array<ShaderStageDesc, 2>{
			ShaderStageDesc{vertex, Types::EShaderType::VERTEX},
			ShaderStageDesc{fragment, Types::EShaderType::FRAGMENT}
		};

		auto program = CreateProgram(
			ShaderInputInfo{
				.path = "N/A",
				.name = "DefaultProgram"
			},
			shaders,
			{},
			{},
			true // Force no logging for default program (we expect it to succeed, otherwise we have a problem)
		);

		OVASSERT(program != nullptr, "Failed to create default shader program");
		return std::move(program);
	}

	std::optional<std::string> ParseIncludeDirective(const std::string_view line)
	{
		const auto start = line.find('"');
		const auto end = line.find('"', start + 1);

		if (start != std::string_view::npos && end != std::string_view::npos && end > start)
		{
			return std::make_optional<std::string>(line.substr(start + 1, end - start - 1));
		}

		return std::nullopt;
	}

	/**
	* Loads a shader file (ovfx) and its included files (ovfxh) recursively.
	*/
	ShaderLoadResult LoadShader(
		const ShaderInputInfo& p_shaderInputInfo,
		const std::string& p_filePath,
		OvRendering::Resources::Loaders::ShaderLoader::FilePathParserCallback p_pathParser
	)
	{
		std::ifstream file(p_filePath);

		if (!file.is_open())
		{
			OVLOG_ERROR(std::format("[Shader Loading] Could not open shader file: \"{}\"", p_filePath));
			return {};
		}

		std::stringstream buffer;
		std::string line;

		while (std::getline(file, line))
		{
			const std::string trimmedLine = Trim(line);

			if (trimmedLine.starts_with(Grammar::kIncludeToken))
			{
				// If the line contains #include, process the included file
				if (const auto includeFilePath = ParseIncludeDirective(line))
				{
					// Recursively load the included file
					const std::string realIncludeFilePath = p_pathParser ? p_pathParser(includeFilePath.value()) : includeFilePath.value();
					const auto result = LoadShader(p_shaderInputInfo, realIncludeFilePath, p_pathParser);
					buffer << result.source << std::endl;
				}
				else
				{
					OVLOG_ERROR(std::format("[Shader Loading] Invalid #include directive in file: \"{}\"", p_filePath));
				}
			}
			else
			{
				// If the line does not contain #include, just append it to the buffer
				buffer << line << std::endl;
			}
		}

		return {
			.inputInfo = p_shaderInputInfo,
			.source = buffer.str()
		};
	}

	/**
	* Parse the laoded shader code and extract the vertex and fragment shaders, as well as features
	*/
	ShaderParseResult ParseShader(const ShaderLoadResult& p_shaderLoadResult)
	{
		std::istringstream stream(p_shaderLoadResult.source); // Add this line to create a stringstream from shaderCode
		std::string line;
		std::unordered_map<Types::EShaderType, std::stringstream> shaderSources;
		OvRendering::Data::FeatureSet userFeatures;
		OvRendering::Data::FeatureSet engineFeatures;
		std::unordered_set<std::string> passes;
		passes.emplace(); // Default pass if none is specified (empty string)

		auto currentType = Types::EShaderType::NONE;

		while (std::getline(stream, line))
		{
			const std::string trimmedLine = Trim(line);

			if (trimmedLine.starts_with(Grammar::kPassToken))
			{
				std::string passName;
				passName.reserve(16); // Reserve some arbitrary space for the pass name

				for (auto& c : trimmedLine |
					std::views::drop(Grammar::kPassToken.size()) |
					std::views::drop_while(isspace) |
					std::views::take_while([](char c) { return !isspace(c); }))
				{
					passName += c;
				}

				passes.insert(passName);
			}
			else if (trimmedLine.starts_with(Grammar::kEngineFeatureToken))
			{
				std::string featureName;
				featureName.reserve(16);

				for (auto& c : trimmedLine |
					std::views::drop(Grammar::kEngineFeatureToken.size()) |
					std::views::drop_while(isspace) |
					std::views::take_while([](char c) { return !isspace(c); }))
				{
					featureName += c;
				}

				engineFeatures.insert(featureName);
			}
			else if (trimmedLine.starts_with(Grammar::kFeatureToken))
			{
				std::string featureName;
				featureName.reserve(16); // Reserve some arbitrary space for the feature name

				for (auto& c : trimmedLine |
					std::views::drop(Grammar::kFeatureToken.size()) |
					std::views::drop_while(isspace) |
					std::views::take_while([](char c) { return !isspace(c); }))
				{
					featureName += c;
				}

				userFeatures.insert(featureName);
			}
			else if (trimmedLine.starts_with(Grammar::kVertexShaderToken))
			{
				currentType = Types::EShaderType::VERTEX;
			}
			else if (trimmedLine.starts_with(Grammar::kFragmentShaderToken))
			{
				currentType = Types::EShaderType::FRAGMENT;
			}
			else if (currentType != Types::EShaderType::NONE)
			{
				shaderSources[currentType] << line << '\n';
			}
		}

		return ShaderParseResult{
			.inputInfo = p_shaderLoadResult.inputInfo,
			.vertexShader = shaderSources[Types::EShaderType::VERTEX].str(),
			.fragmentShader = shaderSources[Types::EShaderType::FRAGMENT].str(),
			.passes = passes,
			.userFeatures = userFeatures,
			.engineFeatures = engineFeatures
		};
	}

	/**
	* Compile and create programs for each shader variant, and assemble them for a shader to use.
	*/
	ShaderAssembleResult AssembleShader(const ShaderParseResult& p_parseResult)
	{
		const auto startTime = std::chrono::high_resolution_clock::now();

		OvRendering::Data::FeatureSet allFeatures = p_parseResult.userFeatures;
		allFeatures.insert(p_parseResult.engineFeatures.begin(), p_parseResult.engineFeatures.end());

		const auto featureVariantCount = (size_t{ 1UL } << allFeatures.size());

		uint32_t failures = 0;

		OvRendering::Resources::Shader::Variants variants;

		// We create as many additional shader programs (variants) as there are passes
		for (const auto& pass : p_parseResult.passes)
		{
			OvRendering::Resources::Shader::FeatureVariants featureVariants;
			featureVariants.reserve(featureVariantCount * p_parseResult.passes.size());

			// We create a shader program (AKA shader variant) for each combination of features.
			// The number of combinations is 2^n, where n is the number of features.
			for (size_t i = 0; i < featureVariantCount; ++i)
			{
				OvRendering::Data::FeatureSet featureSet;
				for (size_t j = 0; j < allFeatures.size(); ++j)
				{
					if (i & (size_t{ 1UL } << j))
					{
						featureSet.insert(*std::next(allFeatures.begin(), j));
					}
				}

				const auto stages = std::to_array<ShaderStageDesc>({
					{ p_parseResult.vertexShader, Types::EShaderType::VERTEX },
					{ p_parseResult.fragmentShader, Types::EShaderType::FRAGMENT }
					});

				auto program = CreateProgram(
					p_parseResult.inputInfo,
					stages,
					pass,
					featureSet
				);

				if (program)
				{
					featureVariants.emplace(featureSet, std::move(program));
				}
				else
				{
					++failures;
				}
			}

			// If no default program was created, we create a default one (fallback)
			if (!featureVariants.contains({}))
			{
				featureVariants.emplace(
					OvRendering::Data::FeatureSet{},
					std::move(CreateDefaultProgram())
				);
			}

			variants.emplace(pass, std::move(featureVariants));
		}

		const auto endTime = std::chrono::high_resolution_clock::now();

		const size_t totalVariantCount = std::accumulate(
			variants.begin(), variants.end(), 0ULL,
			[](const auto& a, const auto& b) {
				return a + b.second.size();
			}
		);

		if (failures > 0)
		{
			if (__LOGGING_SETTINGS.summary)
			{
				OVLOG_ERROR(std::format(
					"[Shader Assembling] {}: {} variant(s) failed to compile.",
					p_parseResult.inputInfo.name,
					failures
				));
			}
		}
		else if (__LOGGING_SETTINGS.summary)
		{
			OVLOG_INFO(std::format(
				"[Shader Assembling] {}: {} variant(s) assembled in {} ms.",
				p_parseResult.inputInfo.name,
				totalVariantCount,
				std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count()
			));
		}

		return ShaderAssembleResult{
			p_parseResult.inputInfo,
			failures,
			std::move(variants),
			p_parseResult.engineFeatures
		};
	}

	ShaderAssembleResult CompileShaderFromFile(
		const std::string& p_filePath,
		OvRendering::Resources::Loaders::ShaderLoader::FilePathParserCallback p_pathParser
	)
	{
		const auto shaderInputInfo = ShaderInputInfo{
			.path = p_filePath,
			.name = std::filesystem::path{ p_filePath }.stem().string()
		};

		const auto shaderLoadResult = LoadShader(shaderInputInfo, p_filePath, p_pathParser);
		const auto shaderParseResult = ParseShader(shaderLoadResult);
		return AssembleShader(shaderParseResult);
	}

	ShaderAssembleResult CompileShaderFromSources(
		const std::string& p_vertexShader,
		const std::string& p_fragmentShader
	)
	{
		const ShaderParseResult shaderParseResult{
			.inputInfo = {
				.path = "N/A",
				.name = "{C++ embedded shader}"
			},
			.vertexShader = p_vertexShader,
			.fragmentShader = p_fragmentShader,
			.passes = {{}}, // Default pass (empty string)
			.userFeatures = {}, // No support for features in embedded shaders
			.engineFeatures = {}
		};

		return AssembleShader(shaderParseResult);
	}
}

namespace OvRendering::Resources::Loaders
{
	ShaderLoader::LoggingSettings ShaderLoader::GetLoggingSettings()
	{
		return __LOGGING_SETTINGS;
	}

	void ShaderLoader::SetLoggingSettings(LoggingSettings p_settings)
	{
		__LOGGING_SETTINGS = p_settings;
	}

	Shader* ShaderLoader::Create(const std::string& p_filePath, FilePathParserCallback p_pathParser)
	{
		auto result = CompileShaderFromFile(p_filePath, p_pathParser);
		return new Shader(p_filePath, std::move(result.variants), std::move(result.engineFeatures));
	}

	Shader* ShaderLoader::CreateFromSource(const std::string& p_vertexShader, const std::string& p_fragmentShader)
	{
		auto result = CompileShaderFromSources(p_vertexShader, p_fragmentShader);
		return new Shader({}, std::move(result.variants));
	}

	void ShaderLoader::Recompile(Shader& p_shader, const std::string& p_filePath, FilePathParserCallback p_pathParser)
	{
		auto result = CompileShaderFromFile(p_filePath, p_pathParser);

		if (result.failures == 0)
		{
			p_shader.SetVariants(std::move(result.variants), std::move(result.engineFeatures));
		}
		else
		{
			OVLOG_ERROR(std::format(
				"[Shader Reload] {}: reloading failed, previous shader programs kept.",
				result.inputInfo.name
			));
		}
	}

	bool ShaderLoader::Destroy(Shader*& p_shader)
	{
		if (p_shader)
		{
			delete p_shader;
			p_shader = nullptr;
			return true;
		}

		return false;
	}
}
