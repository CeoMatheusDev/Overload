/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include "OvDebug/Logger.h"
#include <OvDebug/Assertion.h>
#include <OvRendering/Context/Driver.h>
#include <OvUI/Core/UIManager.h>
#include <OvUI/Styling/Style.h>
#include <OvWindowing/Window.h>

#include <format>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>
#include <optional>

OvUI::Core::UIManager::UIManager(OvWindowing::Window& p_window, Styling::EStyle p_style) :
	m_window(p_window)
{
	ImGui::CreateContext();

	ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true; /* Disable moving windows by dragging another thing than the title bar */
	EnableDocking(false);

	ApplyStyle(p_style);

	// SDL3 + Vulkan backends. The Vulkan device objects come from the
	// rendering driver, which must be created before the UI manager.
	auto* driver = OvRendering::Context::Driver::GetInstance();
	OVASSERT(driver != nullptr, "Cannot initialize ImGui Vulkan backend without a valid Driver instance");

	ImGui_ImplSDL3_InitForVulkan(m_window.GetSdlWindow());

	ImGui_ImplVulkan_InitInfo initInfo = {};
	initInfo.ApiVersion = VK_API_VERSION_1_2;
	initInfo.Instance = driver->GetVkInstance();
	initInfo.PhysicalDevice = driver->GetVkPhysicalDevice();
	initInfo.Device = driver->GetVkDevice();
	initInfo.QueueFamily = driver->GetQueueFamily();
	initInfo.Queue = driver->GetVkQueue();
	initInfo.DescriptorPool = driver->GetDescriptorPool();
	initInfo.MinImageCount = 2;
	initInfo.ImageCount = driver->GetSwapchainImageCount();
	initInfo.PipelineInfoMain.RenderPass = driver->GetBackbufferRenderPass();
	initInfo.PipelineInfoMain.Subpass = 0;
	initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	initInfo.UseDynamicRendering = false;
	initInfo.Allocator = nullptr;
	initInfo.CheckVkResultFn = [](VkResult err) {
		if (err != VK_SUCCESS)
			OVLOG_ERROR(std::format("ImGui Vulkan backend error: {}", static_cast<int>(err)));
	};

	ImGui_ImplVulkan_Init(&initInfo);

	m_contentScaleChangedListener = m_window.ContentScaleChangedEvent += [this](float x, float y) {
		if (m_dpiAware)
		{
			SetScale(); // Recompute scale based on content scale
		}
	};
}

OvUI::Core::UIManager::~UIManager()
{
	m_window.ContentScaleChangedEvent -= m_contentScaleChangedListener;

	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
}

void OvUI::Core::UIManager::ApplyStyle(Styling::EStyle p_style)
{
	m_currentStyle = p_style;

	auto& style = Styling::Style::Get();
	using enum Styling::EStyle;
	switch (p_style)
	{
	case IM_CLASSIC_STYLE: style.ApplyImClassicStyle();   break;
	case IM_DARK_STYLE:    style.ApplyImDarkStyle();      break;
	case IM_LIGHT_STYLE:   style.ApplyImLightStyle();     break;
	case DUNE_DARK:        style.ApplyDuneDarkStyle();    break;
	case DEFAULT_DARK:     style.ApplyDefaultDarkStyle(); break;
	case EVEN_DARKER:      style.ApplyEvenDarkerStyle();  break;
	}

	style.ApplyToImGui(m_scale);
}

bool OvUI::Core::UIManager::LoadFont(const std::string& p_id, const std::filesystem::path& p_path, std::optional<float> p_fontSize)
{
	if (m_fonts.find(p_id) == m_fonts.end())
	{
		auto& io = ImGui::GetIO();
		const auto utf8Path = p_path.u8string();
		ImFont* fontInstance = io.Fonts->AddFontFromFileTTF(
			reinterpret_cast<const char*>(utf8Path.c_str()),
			p_fontSize.value_or(0.0f)
		);

		if (fontInstance)
		{
			m_fonts[p_id] = fontInstance;
			return true;
		}
	}
	
	return false;
}

bool OvUI::Core::UIManager::UnloadFont(const std::string & p_id)
{
	if (m_fonts.find(p_id) != m_fonts.end())
	{
		m_fonts.erase(p_id);
		return true;
	}

	return false;
}

bool OvUI::Core::UIManager::UseFont(const std::string & p_id)
{
	auto foundFont = m_fonts.find(p_id);

	if (foundFont != m_fonts.end())
	{
		ImGui::GetIO().FontDefault = foundFont->second;
		return true;
	}

	return false;
}

void OvUI::Core::UIManager::UseDefaultFont()
{
	ImGui::GetIO().FontDefault = nullptr;
}

void OvUI::Core::UIManager::SetScale(std::optional<float> p_scale)
{
	m_dpiAware = !p_scale.has_value();

	if (m_dpiAware)
	{
		const auto contentScale = m_window.GetContentScale();
		m_scale = std::max(contentScale.first, contentScale.second);
	}
	else
	{
		m_scale = p_scale.value();
	}

	if (m_scale < 1.0f)
	{
		OVLOG_WARNING("UI scale values lower than 1.0f are not supported!");
		m_scale = 1.0f;
	}

	ApplyStyle(m_currentStyle);
}

float OvUI::Core::UIManager::GetScale() const
{
	return m_scale;
}

void OvUI::Core::UIManager::EnableEditorLayoutSave(bool p_value)
{
	if (p_value)
		ImGui::GetIO().IniFilename = m_layoutSaveFilename.c_str();
	else
		ImGui::GetIO().IniFilename = nullptr;
}

bool OvUI::Core::UIManager::IsEditorLayoutSaveEnabled() const
{
	return ImGui::GetIO().IniFilename != nullptr;
}

void OvUI::Core::UIManager::SetEditorLayoutSaveFilename(const std::string & p_filename)
{
	m_layoutSaveFilename = p_filename;
	if (IsEditorLayoutSaveEnabled())
		ImGui::GetIO().IniFilename = m_layoutSaveFilename.c_str();
}

void OvUI::Core::UIManager::SetEditorLayoutAutosaveFrequency(float p_frequency)
{
	ImGui::GetIO().IniSavingRate = p_frequency;
}

float OvUI::Core::UIManager::GetEditorLayoutAutosaveFrequency(float p_frequeny)
{
	return ImGui::GetIO().IniSavingRate;
}

void OvUI::Core::UIManager::EnableMouse(bool p_value)
{
	if (p_value)
		ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
	else
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouse;
}

void OvUI::Core::UIManager::EnableDocking(bool p_value)
{
	m_dockingState = p_value;

	if (p_value)
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	else
		ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_DockingEnable;
}

void OvUI::Core::UIManager::ResetLayout(const std::string& p_config) const
{
	ImGui::LoadIniSettingsFromDisk(p_config.c_str());
}

void OvUI::Core::UIManager::SaveLayout(const std::string& p_path) const
{
	ImGui::SaveIniSettingsToDisk(p_path.c_str());
}

bool OvUI::Core::UIManager::IsDockingEnabled() const
{
	return m_dockingState;
}

void OvUI::Core::UIManager::SetCanvas(Modules::Canvas& p_canvas)
{
	RemoveCanvas();

	m_currentCanvas = &p_canvas;
}

void OvUI::Core::UIManager::RemoveCanvas()
{
	m_currentCanvas = nullptr;
}

void OvUI::Core::UIManager::Render()
{
	if (m_currentCanvas)
	{
		m_currentCanvas->Draw();

		if (auto* driver = OvRendering::Context::Driver::GetInstance())
		{
			bool isFramebuffer = false;
			if (auto commandBuffer = driver->GetRecordCommandBuffer(isFramebuffer))
			{
				driver->EnsureRenderPassStarted();
				ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
			}
		}
	}
}

