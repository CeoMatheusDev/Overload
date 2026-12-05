/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <vulkan/vulkan.hpp>
#include <tracy/Tracy.hpp>

#include <OvDebug/Logger.h>

#include <OvRendering/Backend/VulkanBackend.h>

namespace OvRendering::Backend
{
	class VulkanBackend::Impl
	{
	public:
		void Initialize(const OvRendering::Settings::DriverSettings& p_settings)
		{
			OVLOG_INFO("Vulkan backend initialization started...");

			// Create Vulkan instance
			CreateInstance(p_settings.debugMode);
			PickPhysicalDevice();
			CreateLogicalDevice();
			CreateCommandPool();

			OVLOG_INFO("Vulkan backend initialized:");
			OVLOG_INFO("\tVendor => " + m_vendor);
			OVLOG_INFO("\tDevice => " + m_deviceName);
			OVLOG_INFO("\tAPI Version => " + std::to_string(VK_API_VERSION_MAJOR(m_apiVersion)) + "." + std::to_string(VK_API_VERSION_MINOR(m_apiVersion)) + "." + std::to_string(VK_API_VERSION_PATCH(m_apiVersion)));
		}

		void OnFrameCompleted()
		{
			// TracyGpuCollect; // No-op in this context
		}

		void SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height)
		{
			m_viewport = vk::Viewport(static_cast<float>(p_x), static_cast<float>(p_y),
				static_cast<float>(p_width), static_cast<float>(p_height), 0.0f, 1.0f);
			m_scissor = vk::Rect2D(vk::Offset2D(static_cast<int32_t>(p_x), static_cast<int32_t>(p_y)),
				vk::Extent2D(p_width, p_height));
		}

		void Clear(bool p_colorBuffer, bool /*p_depthBuffer*/, bool /*p_stencilBuffer*/, const OvMaths::FVector4& p_color)
		{
			if (p_colorBuffer)
			{
				m_clearColor = vk::ClearColorValue(std::array<float, 4>{p_color.x, p_color.y, p_color.z, p_color.w});
			}
			m_clearDepthStencil = vk::ClearDepthStencilValue(1.0f, 0);
			m_clearFlags = p_colorBuffer ? vk::AttachmentLoadOp::eClear : vk::AttachmentLoadOp::eDontCare;
		}

		void Draw(const Data::PipelineState& /*p_pso*/, const Resources::IMesh& /*p_mesh*/, baregl::types::EPrimitiveMode /*p_primitiveMode*/, uint32_t /*p_instances*/)
		{
			// Vulkan draw implementation would go here
		}

		void SetPipelineState(const Data::PipelineState& p_state)
		{
			m_pipelineState = p_state;
		}

		void ResetPipelineState()
		{
			m_pipelineState = m_defaultPipelineState;
		}

		Data::PipelineState CreatePipelineState() const
		{
			return m_defaultPipelineState;
		}

		std::string_view GetVendor() const { return m_vendor; }
		std::string_view GetHardware() const { return m_deviceName; }
		std::string_view GetVersion() const { return m_version; }
		std::string_view GetShadingLanguageVersion() const { return m_shadingLanguageVersion; }

	private:
		static bool Contains(const std::vector<vk::ExtensionProperties>& p_available, std::string_view p_name)
		{
			return std::any_of(p_available.begin(), p_available.end(), [p_name](const auto& p_extension) {
				return p_name == p_extension.extensionName.data();
			});
		}

		// Layers and extensions are only requested when present: instance creation
		// fails otherwise, e.g. on machines without the Vulkan SDK installed.
		void CreateInstance(bool p_debugMode)
		{
			const uint32_t loaderVersion = vk::enumerateInstanceVersion();
			if (loaderVersion < VK_API_VERSION_1_1)
			{
				throw std::runtime_error("Vulkan 1.1 or newer is required");
			}

			vk::ApplicationInfo appInfo("Overload", 1, "Overload Engine", 1, std::min(loaderVersion, VK_API_VERSION_1_3));

			std::vector<const char*> layers;
			std::vector<const char*> extensions;

			const auto availableExtensions = vk::enumerateInstanceExtensionProperties();
			const auto requestExtension = [&](const char* p_name) {
				if (Contains(availableExtensions, p_name)) extensions.push_back(p_name);
			};

			if (p_debugMode)
			{
				constexpr const char* validationLayer = "VK_LAYER_KHRONOS_validation";
				const auto availableLayers = vk::enumerateInstanceLayerProperties();
				const bool hasValidation = std::any_of(availableLayers.begin(), availableLayers.end(), [&](const auto& p_layer) {
					return std::string_view(validationLayer) == p_layer.layerName.data();
				});

				if (hasValidation) layers.push_back(validationLayer);
				else OVLOG_WARNING("Vulkan validation layer not found");

				requestExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
			}

			// Surface extensions, named literally to avoid the platform headers.
			requestExtension(VK_KHR_SURFACE_EXTENSION_NAME);
#if defined(_WIN32)
			requestExtension("VK_KHR_win32_surface");
#else
			requestExtension("VK_KHR_xlib_surface");
#endif

			vk::InstanceCreateInfo createInfo({}, &appInfo, layers, extensions);
			m_instance = vk::createInstanceUnique(createInfo);

			m_version = "Vulkan " + std::to_string(VK_API_VERSION_MAJOR(loaderVersion)) + "." +
				std::to_string(VK_API_VERSION_MINOR(loaderVersion)) + "." +
				std::to_string(VK_API_VERSION_PATCH(loaderVersion));
		}

		static std::optional<uint32_t> FindGraphicsQueueFamily(vk::PhysicalDevice p_device)
		{
			const auto families = p_device.getQueueFamilyProperties();

			for (uint32_t i = 0; i < families.size(); ++i)
			{
				if (families[i].queueFlags & vk::QueueFlagBits::eGraphics) return i;
			}

			return std::nullopt;
		}

		// Takes the first discrete GPU that can do graphics, or else the first device that can.
		void PickPhysicalDevice()
		{
			for (const auto& device : m_instance->enumeratePhysicalDevices())
			{
				const auto family = FindGraphicsQueueFamily(device);
				if (!family) continue;

				const auto props = device.getProperties();
				const bool discrete = props.deviceType == vk::PhysicalDeviceType::eDiscreteGpu;

				if (!m_physicalDevice || discrete)
				{
					m_physicalDevice = device;
					m_graphicsQueueFamily = *family;
					m_deviceName = props.deviceName.data();
					m_apiVersion = props.apiVersion;
					m_vendor = GetVendorString(props.vendorID);
				}

				if (discrete) break;
			}

			if (!m_physicalDevice)
			{
				throw std::runtime_error("No Vulkan device with a graphics queue was found");
			}
		}

		void CreateLogicalDevice()
		{
			float queuePriority = 1.0f;
			vk::DeviceQueueCreateInfo queueInfo({}, m_graphicsQueueFamily, 1, &queuePriority);

			vk::PhysicalDeviceFeatures deviceFeatures;
			deviceFeatures.samplerAnisotropy = m_physicalDevice.getFeatures().samplerAnisotropy;

			std::vector<const char*> deviceExtensions;
			if (Contains(m_physicalDevice.enumerateDeviceExtensionProperties(), VK_KHR_SWAPCHAIN_EXTENSION_NAME))
			{
				deviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
			}

			vk::DeviceCreateInfo deviceInfo;
			deviceInfo.queueCreateInfoCount = 1;
			deviceInfo.pQueueCreateInfos = &queueInfo;
			deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
			deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();
			deviceInfo.pEnabledFeatures = &deviceFeatures;

			m_device = m_physicalDevice.createDeviceUnique(deviceInfo);
			m_graphicsQueue = m_device->getQueue(m_graphicsQueueFamily, 0);
		}

		void CreateCommandPool()
		{
			vk::CommandPoolCreateInfo poolInfo(vk::CommandPoolCreateFlagBits::eResetCommandBuffer, m_graphicsQueueFamily);
			m_commandPool = m_device->createCommandPoolUnique(poolInfo);
		}

		std::string GetVendorString(uint32_t p_vendorID)
		{
			switch (p_vendorID)
			{
			case 0x10DE: return "NVIDIA";
			case 0x1002: return "AMD";
			case 0x8086: return "Intel";
			case 0x13B5: return "ARM";
			case 0x5143: return "Qualcomm";
			case 0x1010: return "ImgTec";
			default: return "Unknown";
			}
		}

		vk::UniqueInstance m_instance;
		vk::PhysicalDevice m_physicalDevice;
		vk::UniqueDevice m_device;
		vk::Queue m_graphicsQueue;
		vk::UniqueCommandPool m_commandPool;

		uint32_t m_graphicsQueueFamily = UINT32_MAX;
		uint32_t m_apiVersion = 0;
		std::string m_vendor;
		std::string m_deviceName;
		std::string m_version;
		std::string m_shadingLanguageVersion = "GLSL 4.60 / SPIR-V 1.5";

		Data::PipelineState m_defaultPipelineState;
		Data::PipelineState m_pipelineState;

		vk::Viewport m_viewport;
		vk::Rect2D m_scissor;
		vk::ClearColorValue m_clearColor;
		vk::ClearDepthStencilValue m_clearDepthStencil;
		vk::AttachmentLoadOp m_clearFlags = vk::AttachmentLoadOp::eClear;
	};

	VulkanBackend::VulkanBackend() : m_impl(std::make_unique<Impl>()) {}
	VulkanBackend::~VulkanBackend() = default;

	void VulkanBackend::Initialize(const OvRendering::Settings::DriverSettings& p_settings)
	{
		m_impl->Initialize(p_settings);
	}

	void VulkanBackend::OnFrameCompleted()
	{
		m_impl->OnFrameCompleted();
	}

	void VulkanBackend::SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height)
	{
		m_impl->SetViewport(p_x, p_y, p_width, p_height);
	}

	void VulkanBackend::Clear(bool p_colorBuffer, bool p_depthBuffer, bool p_stencilBuffer, const OvMaths::FVector4& p_color)
	{
		m_impl->Clear(p_colorBuffer, p_depthBuffer, p_stencilBuffer, p_color);
	}

	void VulkanBackend::Draw(const Data::PipelineState& p_pso, const Resources::IMesh& p_mesh, baregl::types::EPrimitiveMode p_primitiveMode, uint32_t p_instances)
	{
		m_impl->Draw(p_pso, p_mesh, p_primitiveMode, p_instances);
	}

	void VulkanBackend::SetPipelineState(const Data::PipelineState& p_state)
	{
		m_impl->SetPipelineState(p_state);
	}

	void VulkanBackend::ResetPipelineState()
	{
		m_impl->ResetPipelineState();
	}

	Data::PipelineState VulkanBackend::CreatePipelineState() const
	{
		return m_impl->CreatePipelineState();
	}

	std::string_view VulkanBackend::GetVendor() const
	{
		return m_impl->GetVendor();
	}

	std::string_view VulkanBackend::GetHardware() const
	{
		return m_impl->GetHardware();
	}

	std::string_view VulkanBackend::GetVersion() const
	{
		return m_impl->GetVersion();
	}

	std::string_view VulkanBackend::GetShadingLanguageVersion() const
	{
		return m_impl->GetShadingLanguageVersion();
	}

	OvRendering::Settings::ERenderingBackend VulkanBackend::GetBackendType() const
	{
		return OvRendering::Settings::ERenderingBackend::VULKAN;
	}
}