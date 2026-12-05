/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <cstdint>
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
		void CreateInstance(bool p_debugMode)
		{
			vk::ApplicationInfo appInfo("Overload", 1, "Overload Engine", 1, VK_API_VERSION_1_3);

			std::vector<const char*> layers;
			std::vector<const char*> extensions;

			if (p_debugMode)
			{
				layers.push_back("VK_LAYER_KHRONOS_validation");
				extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
			}

			extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);
#ifdef VK_USE_PLATFORM_XCB_KHR
			extensions.push_back(VK_KHR_XCB_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_XLIB_KHR)
			extensions.push_back(VK_KHR_XLIB_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_WAYLAND_KHR)
			extensions.push_back(VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME);
#elif defined(VK_USE_PLATFORM_WIN32_KHR)
			extensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
#endif

			vk::InstanceCreateInfo createInfo({}, &appInfo, layers, extensions);
			m_instance = vk::createInstanceUnique(createInfo);

			uint32_t version = 0;
			if (vk::enumerateInstanceVersion(&version) == vk::Result::eSuccess)
			{
				m_version = "Vulkan " + std::to_string(VK_API_VERSION_MAJOR(version)) + "." +
					std::to_string(VK_API_VERSION_MINOR(version)) + "." +
					std::to_string(VK_API_VERSION_PATCH(version));
			}
			else
			{
				m_version = "Vulkan Unknown";
			}
		}

		void PickPhysicalDevice()
		{
			auto devices = m_instance->enumeratePhysicalDevices();
			for (const auto& device : devices)
			{
				auto props = device.getProperties();

				// Prefer discrete GPU
				if (props.deviceType == vk::PhysicalDeviceType::eDiscreteGpu)
				{
					m_physicalDevice = device;
					m_deviceName = props.deviceName.data();
					m_apiVersion = props.apiVersion;
					m_vendor = GetVendorString(props.vendorID);
					break;
				}
			}

			// Fallback to first device
			if (!m_physicalDevice && !devices.empty())
			{
				m_physicalDevice = devices[0];
				auto props = m_physicalDevice.getProperties();
				m_deviceName = props.deviceName.data();
				m_apiVersion = props.apiVersion;
				m_vendor = GetVendorString(props.vendorID);
			}
		}

		void CreateLogicalDevice()
		{
			// Find queue families
			auto queueProps = m_physicalDevice.getQueueFamilyProperties();
			uint32_t graphicsQueueFamily = UINT32_MAX;

			for (uint32_t i = 0; i < queueProps.size(); ++i)
			{
				if (queueProps[i].queueFlags & vk::QueueFlagBits::eGraphics)
				{
					graphicsQueueFamily = i;
					break;
				}
			}

			if (graphicsQueueFamily == UINT32_MAX)
			{
				OVLOG_ERROR("Failed to find graphics queue family");
				return;
			}

			m_graphicsQueueFamily = graphicsQueueFamily;

			float queuePriority = 1.0f;
			vk::DeviceQueueCreateInfo queueInfo({}, graphicsQueueFamily, 1, &queuePriority);

			vk::PhysicalDeviceFeatures deviceFeatures;
			deviceFeatures.samplerAnisotropy = VK_TRUE;

			std::vector<const char*> deviceExtensions = {
				VK_KHR_SWAPCHAIN_EXTENSION_NAME
			};

			vk::DeviceCreateInfo deviceInfo;
			deviceInfo.queueCreateInfoCount = 1;
			deviceInfo.pQueueCreateInfos = &queueInfo;
			deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
			deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();
			deviceInfo.pEnabledFeatures = &deviceFeatures;

			m_device = m_physicalDevice.createDeviceUnique(deviceInfo);
			m_graphicsQueue = m_device->getQueue(graphicsQueueFamily, 0);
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