/**
* @project: Overload
* @author: Overload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <cstring>
#include <format>
#include <set>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <tracy/Tracy.hpp>

#include <OvDebug/Assertion.h>
#include <OvDebug/Logger.h>

#include <OvRendering/Context/Driver.h>
#include <OvRendering/Graphics/Buffer.h>
#include <OvRendering/Graphics/Framebuffer.h>
#include <OvRendering/Graphics/ShaderProgram.h>
#include <OvRendering/Utils/Conversions.h>
#include <OvRendering/Utils/Profiling.h>

namespace
{
	std::string FormatVersion(uint32_t p_version)
	{
		return std::format("{}.{}.{}",
			VK_VERSION_MAJOR(p_version),
			VK_VERSION_MINOR(p_version),
			VK_VERSION_PATCH(p_version));
	}

	VkDebugUtilsMessengerCreateInfoEXT MakeDebugMessengerInfo()
	{
		VkDebugUtilsMessengerCreateInfoEXT info{};
		info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
		info.messageSeverity =
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
		info.messageType =
			VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
			VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
		info.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT,
			VkDebugUtilsMessageTypeFlagsEXT,
			const VkDebugUtilsMessengerCallbackDataEXT* p_data,
			void*) -> VkBool32
		{
			if (p_data && p_data->pMessage)
				OVLOG_WARNING(std::format("[Vulkan Validation] {}", p_data->pMessage));
			return VK_FALSE;
		};
		return info;
	}
}

OvRendering::Context::Driver* OvRendering::Context::Driver::s_instance = nullptr;

OvRendering::Context::Driver::Driver(const OvRendering::Settings::DriverSettings& p_driverSettings) :
	m_settings(p_driverSettings),
	m_window(p_driverSettings.window),
	m_defaultPipelineState(p_driverSettings.defaultPipelineState.value_or(Data::PipelineState{})),
	m_pipelineState(m_defaultPipelineState)
{
	OVASSERT(m_window != nullptr, "OvRendering::Context::Driver requires a window (DriverSettings::window)");

	s_instance = this;

	CreateInstance(p_driverSettings);
	PickPhysicalDevice();
	CreateLogicalDevice();
	CreateSwapchain();
	CreateCommandRecorders();
	CreateDescriptorPools();
	CreateGlobalDescriptorSets();

	{
		VkPhysicalDeviceProperties props{};
		vkGetPhysicalDeviceProperties(m_physicalDevice, &props);
		m_hardware = props.deviceName;
		m_version = std::format("Vulkan {}", FormatVersion(props.apiVersion));
		m_shadingLanguageVersion = std::format("SPIR-V (glslang) / Vulkan {}", FormatVersion(props.apiVersion));
		m_vendor = std::format("vendorID 0x{:04x}", props.vendorID);
	}

	OVLOG_INFO("Graphics driver initialized (Vulkan):");
	OVLOG_INFO("\tVendor => " + m_vendor);
	OVLOG_INFO("\tHardware => " + m_hardware);
	OVLOG_INFO("\tVersion => " + m_version);
	OVLOG_INFO("\tShading Language => " + m_shadingLanguageVersion);
	OVLOG_INFO(std::format("\tSwapchain => {}x{} ({})",
		m_swapchainExtent.width, m_swapchainExtent.height,
		static_cast<int>(m_swapchainImages.size())));
}

OvRendering::Context::Driver::~Driver()
{
	if (m_device != VK_NULL_HANDLE)
		vkDeviceWaitIdle(m_device);

	DestroyPipelines();

	for (auto& [binding, gb] : m_globalBindings)
	{
		for (uint32_t i = 0; i < kFramesInFlight; ++i)
		{
			if (gb.slotBuffers[i] != VK_NULL_HANDLE)
				vkDestroyBuffer(m_device, gb.slotBuffers[i], nullptr);
			if (gb.slotMemories[i] != VK_NULL_HANDLE)
				vkFreeMemory(m_device, gb.slotMemories[i], nullptr);
		}
	}
	m_globalBindings.clear();

	if (m_globalSetLayout != VK_NULL_HANDLE)
		vkDestroyDescriptorSetLayout(m_device, m_globalSetLayout, nullptr);
	if (m_descriptorPool != VK_NULL_HANDLE)
		vkDestroyDescriptorPool(m_device, m_descriptorPool, nullptr);

	for (auto& slot : m_frames)
	{
		if (slot.commandBuffer != VK_NULL_HANDLE)
		{
			// Command buffers are freed with the pool
		}
		if (slot.imageAvailable != VK_NULL_HANDLE)
			vkDestroySemaphore(m_device, slot.imageAvailable, nullptr);
		if (slot.renderFinished != VK_NULL_HANDLE)
			vkDestroySemaphore(m_device, slot.renderFinished, nullptr);
		if (slot.fence != VK_NULL_HANDLE)
			vkDestroyFence(m_device, slot.fence, nullptr);
	}

	if (m_commandPool != VK_NULL_HANDLE)
		vkDestroyCommandPool(m_device, m_commandPool, nullptr);
	if (m_oneTimePool != VK_NULL_HANDLE)
		vkDestroyCommandPool(m_device, m_oneTimePool, nullptr);

	for (auto& [key, renderPass] : m_framebufferRenderPasses)
	{
		(void)key;
		vkDestroyRenderPass(m_device, renderPass, nullptr);
	}
	m_framebufferRenderPasses.clear();

	DestroySwapchain();

	if (m_device != VK_NULL_HANDLE)
		vkDestroyDevice(m_device, nullptr);
	if (m_surface != VK_NULL_HANDLE)
		vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
	if (m_debugMessenger != VK_NULL_HANDLE)
	{
		const auto destroyFn = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
			vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));
		if (destroyFn)
			destroyFn(m_instance, m_debugMessenger, nullptr);
	}
	if (m_instance != VK_NULL_HANDLE)
		vkDestroyInstance(m_instance, nullptr);

	s_instance = nullptr;
}

OvRendering::Context::Driver* OvRendering::Context::Driver::GetInstance()
{
	return s_instance;
}

void OvRendering::Context::Driver::CreateInstance(const Settings::DriverSettings& p_settings)
{
	VkApplicationInfo appInfo{};
	appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	appInfo.pApplicationName = "Overload";
	appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.pEngineName = "Overload";
	appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
	appInfo.apiVersion = VK_API_VERSION_1_2;

	std::vector<const char*> extensions;
	extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);

	uint32_t sdlExtensionCount = 0;
	if (const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount))
	{
		for (uint32_t i = 0; i < sdlExtensionCount; ++i)
		{
			if (sdlExtensions[i])
				extensions.push_back(sdlExtensions[i]);
		}
	}

	const bool wantDebug = p_settings.debugMode;

	std::vector<VkLayerProperties> availableLayers;
	uint32_t layerCount = 0;
	vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
	availableLayers.resize(layerCount);
	if (layerCount > 0)
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

	const bool validationAvailable = std::any_of(availableLayers.begin(), availableLayers.end(),
		[](const VkLayerProperties& l) { return std::string(l.layerName) == "VK_LAYER_KHRONOS_validation"; });

	std::vector<const char*> layers;
	if (wantDebug && validationAvailable)
	{
		layers.push_back("VK_LAYER_KHRONOS_validation");
		extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
	}

	VkInstanceCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
	createInfo.ppEnabledExtensionNames = extensions.data();
	createInfo.enabledLayerCount = static_cast<uint32_t>(layers.size());
	createInfo.ppEnabledLayerNames = layers.data();

	auto debugInfo = MakeDebugMessengerInfo();
	if (!layers.empty())
		createInfo.pNext = &debugInfo;

	const VkResult result = vkCreateInstance(&createInfo, nullptr, &m_instance);
	OVASSERT(result == VK_SUCCESS, std::format("Failed to create Vulkan instance ({})", static_cast<int>(result)));

	// Surface
	if (!SDL_Vulkan_CreateSurface(m_window->GetSdlWindow(), m_instance, nullptr, &m_surface))
		OVASSERT(false, "Failed to create Vulkan surface from SDL window");

	if (!layers.empty())
	{
		const auto createFn = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
			vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));
		if (createFn)
		{
			if (createFn(m_instance, &debugInfo, nullptr, &m_debugMessenger) != VK_SUCCESS)
				OVLOG_WARNING("Failed to create Vulkan debug messenger");
		}
	}
}

void OvRendering::Context::Driver::PickPhysicalDevice()
{
	uint32_t deviceCount = 0;
	vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);
	OVASSERT(deviceCount > 0, "No Vulkan-capable physical device found");

	std::vector<VkPhysicalDevice> devices(deviceCount);
	vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());

	VkPhysicalDevice best = VK_NULL_HANDLE;
	int bestScore = -1;

	for (const auto device : devices)
	{
		VkPhysicalDeviceProperties props{};
		vkGetPhysicalDeviceProperties(device, &props);

		uint32_t queueCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, nullptr);
		std::vector<VkQueueFamilyProperties> queues(queueCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, queues.data());

		uint32_t extCount = 0;
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, nullptr);
		std::vector<VkExtensionProperties> exts(extCount);
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, exts.data());
		const bool hasSwapchain = std::any_of(exts.begin(), exts.end(),
			[](const VkExtensionProperties& e) { return std::string(e.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME; });

		if (!hasSwapchain)
			continue;

		// Verify at least one graphics+present family exists (indices checked again at device creation)
		bool usable = false;
		for (uint32_t i = 0; i < queueCount; ++i)
		{
			if (!(queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
				continue;
			VkBool32 present = VK_FALSE;
			vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_surface, &present);
			if (present)
			{
				usable = true;
				break;
			}
		}
		if (!usable)
			continue;

		int score = 1;
		if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
			score += 100;
		else if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
			score += 50;

		if (score > bestScore)
		{
			bestScore = score;
			best = device;
		}
	}

	OVASSERT(best != VK_NULL_HANDLE, "No suitable Vulkan physical device (graphics + present + swapchain) found");
	m_physicalDevice = best;
}

void OvRendering::Context::Driver::CreateLogicalDevice()
{
	uint32_t queueCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(m_physicalDevice, &queueCount, nullptr);
	std::vector<VkQueueFamilyProperties> queues(queueCount);
	vkGetPhysicalDeviceQueueFamilyProperties(m_physicalDevice, &queueCount, queues.data());

	uint32_t chosenFamily = UINT32_MAX;
	for (uint32_t i = 0; i < queueCount; ++i)
	{
		if (!(queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
			continue;
		VkBool32 present = VK_FALSE;
		vkGetPhysicalDeviceSurfaceSupportKHR(m_physicalDevice, i, m_surface, &present);
		if (present)
		{
			chosenFamily = i;
			break;
		}
	}
	OVASSERT(chosenFamily != UINT32_MAX, "No graphics+present queue family found");
	m_queueFamily = chosenFamily;

	const float priority = 1.0f;
	VkDeviceQueueCreateInfo queueInfo{};
	queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueInfo.queueFamilyIndex = m_queueFamily;
	queueInfo.queueCount = 1;
	queueInfo.pQueuePriorities = &priority;

	const char* deviceExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

	VkPhysicalDeviceFeatures features{};
	features.samplerAnisotropy = VK_FALSE;

	VkDeviceCreateInfo deviceInfo{};
	deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceInfo.queueCreateInfoCount = 1;
	deviceInfo.pQueueCreateInfos = &queueInfo;
	deviceInfo.enabledExtensionCount = 1;
	deviceInfo.ppEnabledExtensionNames = &deviceExtension;
	deviceInfo.pEnabledFeatures = &features;

	const VkResult result = vkCreateDevice(m_physicalDevice, &deviceInfo, nullptr, &m_device);
	OVASSERT(result == VK_SUCCESS, std::format("Failed to create Vulkan logical device ({})", static_cast<int>(result)));

	vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);
}

void OvRendering::Context::Driver::CreateSwapchain()
{
	VkSurfaceCapabilitiesKHR capabilities{};
	vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &capabilities);

	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, nullptr);
	std::vector<VkSurfaceFormatKHR> formats(formatCount);
	if (formatCount > 0)
		vkGetPhysicalDeviceSurfaceFormatsKHR(m_physicalDevice, m_surface, &formatCount, formats.data());

	VkSurfaceFormatKHR chosenFormat{ VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
	bool foundPreferred = false;
	for (const auto& f : formats)
	{
		if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
		{
			foundPreferred = true;
			break;
		}
	}
	if (!foundPreferred && !formats.empty())
		chosenFormat = formats[0];
	m_swapchainFormat = chosenFormat.format;

	uint32_t presentModeCount = 0;
	vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount, nullptr);
	std::vector<VkPresentModeKHR> presentModes(presentModeCount);
	if (presentModeCount > 0)
		vkGetPhysicalDeviceSurfacePresentModesKHR(m_physicalDevice, m_surface, &presentModeCount, presentModes.data());

	const bool vsync = m_window->GetDevice().HasVsync();
	VkPresentModeKHR chosenPresentMode = VK_PRESENT_MODE_FIFO_KHR;
	auto hasMode = [&](VkPresentModeKHR mode) {
		return std::any_of(presentModes.begin(), presentModes.end(), [&](VkPresentModeKHR m) { return m == mode; });
	};
	if (!vsync && hasMode(VK_PRESENT_MODE_IMMEDIATE_KHR))
		chosenPresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
	else if (!vsync && hasMode(VK_PRESENT_MODE_MAILBOX_KHR))
		chosenPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;

	const auto [fbWidth, fbHeight] = m_window->GetFramebufferSize();

	VkExtent2D extent{};
	if (capabilities.currentExtent.width != UINT32_MAX)
	{
		extent = capabilities.currentExtent;
	}
	else
	{
		extent.width = std::clamp<uint32_t>(fbWidth, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
		extent.height = std::clamp<uint32_t>(fbHeight, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
	}
	m_swapchainExtent = extent;

	uint32_t imageCount = capabilities.minImageCount + 1;
	if (capabilities.maxImageCount > 0)
		imageCount = std::min(imageCount, capabilities.maxImageCount);
	imageCount = std::max(imageCount, 2u);

	VkSwapchainCreateInfoKHR swapInfo{};
	swapInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapInfo.surface = m_surface;
	swapInfo.minImageCount = imageCount;
	swapInfo.imageFormat = chosenFormat.format;
	swapInfo.imageColorSpace = chosenFormat.colorSpace;
	swapInfo.imageExtent = extent;
	swapInfo.imageArrayLayers = 1;
	swapInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	swapInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	swapInfo.preTransform = capabilities.currentTransform;
	swapInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapInfo.presentMode = chosenPresentMode;
	swapInfo.clipped = VK_TRUE;
	swapInfo.oldSwapchain = VK_NULL_HANDLE;

	const VkResult result = vkCreateSwapchainKHR(m_device, &swapInfo, nullptr, &m_swapchain);
	OVASSERT(result == VK_SUCCESS, std::format("Failed to create Vulkan swapchain ({})", static_cast<int>(result)));

	uint32_t actualCount = 0;
	vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, nullptr);
	m_swapchainImages.resize(actualCount);
	vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, m_swapchainImages.data());

	m_swapchainImageViews.resize(actualCount);
	for (uint32_t i = 0; i < actualCount; ++i)
	{
		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = m_swapchainImages[i];
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = m_swapchainFormat;
		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;
		const VkResult vr = vkCreateImageView(m_device, &viewInfo, nullptr, &m_swapchainImageViews[i]);
		OVASSERT(vr == VK_SUCCESS, "Failed to create swapchain image view");
	}

	// Backbuffer render pass (color only)
	VkAttachmentDescription colorAttachment{};
	colorAttachment.format = m_swapchainFormat;
	colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
	colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	colorAttachment.initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	VkAttachmentReference colorRef{};
	colorRef.attachment = 0;
	colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

	VkSubpassDescription subpass{};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = 1;
	subpass.pColorAttachments = &colorRef;

	std::array<VkSubpassDependency, 2> deps{};
	deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
	deps[0].dstSubpass = 0;
	deps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
	deps[1].srcSubpass = 0;
	deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	deps[1].dstStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
	deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	deps[1].dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;

	VkRenderPassCreateInfo rpInfo{};
	rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	rpInfo.attachmentCount = 1;
	rpInfo.pAttachments = &colorAttachment;
	rpInfo.subpassCount = 1;
	rpInfo.pSubpasses = &subpass;
	rpInfo.dependencyCount = static_cast<uint32_t>(deps.size());
	rpInfo.pDependencies = deps.data();

	const VkResult rpr = vkCreateRenderPass(m_device, &rpInfo, nullptr, &m_backbufferRenderPass);
	OVASSERT(rpr == VK_SUCCESS, "Failed to create backbuffer render pass");

	m_backbufferFramebuffers.clear();
	m_backbufferFramebuffers.resize(m_swapchainImages.size(), VK_NULL_HANDLE);
	for (uint32_t i = 0; i < actualCount; ++i)
	{
		VkFramebufferCreateInfo fbInfo{};
		fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		fbInfo.renderPass = m_backbufferRenderPass;
		fbInfo.attachmentCount = 1;
		fbInfo.pAttachments = &m_swapchainImageViews[i];
		fbInfo.width = extent.width;
		fbInfo.height = extent.height;
		fbInfo.layers = 1;
		OVASSERT(vkCreateFramebuffer(m_device, &fbInfo, nullptr, &m_backbufferFramebuffers[i]) == VK_SUCCESS,
			"Failed to create backbuffer framebuffer");
	}

	m_swapchainLayout = VK_IMAGE_LAYOUT_UNDEFINED;
}

void OvRendering::Context::Driver::DestroySwapchain()
{
	if (m_device == VK_NULL_HANDLE)
		return;

	DestroyPipelines();

	if (m_backbufferRenderPass != VK_NULL_HANDLE)
	{
		vkDestroyRenderPass(m_device, m_backbufferRenderPass, nullptr);
		m_backbufferRenderPass = VK_NULL_HANDLE;
	}
	for (auto fb : m_backbufferFramebuffers)
	{
		if (fb != VK_NULL_HANDLE)
			vkDestroyFramebuffer(m_device, fb, nullptr);
	}
	m_backbufferFramebuffers.clear();
	for (auto view : m_swapchainImageViews)
	{
		if (view != VK_NULL_HANDLE)
			vkDestroyImageView(m_device, view, nullptr);
	}
	m_swapchainImageViews.clear();
	m_swapchainImages.clear();
	if (m_swapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
		m_swapchain = VK_NULL_HANDLE;
	}
}

void OvRendering::Context::Driver::CreateCommandRecorders()
{
	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = m_queueFamily;

	OVASSERT(vkCreateCommandPool(m_device, &poolInfo, nullptr, &m_commandPool) == VK_SUCCESS,
		"Failed to create command pool");

	VkCommandPoolCreateInfo oneTimeInfo = poolInfo;
	oneTimeInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
	OVASSERT(vkCreateCommandPool(m_device, &oneTimeInfo, nullptr, &m_oneTimePool) == VK_SUCCESS,
		"Failed to create one-time command pool");

	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.commandPool = m_commandPool;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = 1;

	VkSemaphoreCreateInfo semInfo{};
	semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for (uint32_t i = 0; i < kFramesInFlight; ++i)
	{
		auto& slot = m_frames[i];
		OVASSERT(vkAllocateCommandBuffers(m_device, &allocInfo, &slot.commandBuffer) == VK_SUCCESS,
			"Failed to allocate command buffer");
		OVASSERT(vkCreateSemaphore(m_device, &semInfo, nullptr, &slot.imageAvailable) == VK_SUCCESS,
			"Failed to create semaphore");
		OVASSERT(vkCreateSemaphore(m_device, &semInfo, nullptr, &slot.renderFinished) == VK_SUCCESS,
			"Failed to create semaphore");
		OVASSERT(vkCreateFence(m_device, &fenceInfo, nullptr, &slot.fence) == VK_SUCCESS,
			"Failed to create fence");
	}
}

void OvRendering::Context::Driver::CreateDescriptorPools()
{
	std::array<VkDescriptorPoolSize, 4> sizes{};
	sizes[0] = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 4096 };
	sizes[1] = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1024 };
	sizes[2] = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8192 };
	sizes[3] = { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1024 };

	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	poolInfo.maxSets = 8192;
	poolInfo.poolSizeCount = static_cast<uint32_t>(sizes.size());
	poolInfo.pPoolSizes = sizes.data();

	OVASSERT(vkCreateDescriptorPool(m_device, &poolInfo, nullptr, &m_descriptorPool) == VK_SUCCESS,
		"Failed to create descriptor pool");
}

void OvRendering::Context::Driver::CreateGlobalDescriptorSets()
{
	std::array<VkDescriptorSetLayoutBinding, 4> bindings{};
	bindings[0] = { kGlobalBindingEngineUBO, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr };
	bindings[1] = { kGlobalBindingReflectionUBO, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr };
	bindings[2] = { kGlobalBindingLightsSSBO, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr };
	bindings[3] = { kGlobalBindingSkinningSSBO, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr };

	VkDescriptorSetLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
	layoutInfo.pBindings = bindings.data();

	OVASSERT(vkCreateDescriptorSetLayout(m_device, &layoutInfo, nullptr, &m_globalSetLayout) == VK_SUCCESS,
		"Failed to create global descriptor set layout");

	VkDescriptorSetAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocInfo.descriptorPool = m_descriptorPool;
	allocInfo.descriptorSetCount = 1;
	allocInfo.pSetLayouts = &m_globalSetLayout;

	for (uint32_t i = 0; i < kFramesInFlight; ++i)
	{
		OVASSERT(vkAllocateDescriptorSets(m_device, &allocInfo, &m_globalDescriptorSets[i]) == VK_SUCCESS,
			"Failed to allocate global descriptor set");
	}
}

void OvRendering::Context::Driver::DestroyPipelines()
{
	for (auto& [key, pipeline] : m_pipelines)
	{
		(void)key;
		if (pipeline != VK_NULL_HANDLE)
			vkDestroyPipeline(m_device, pipeline, nullptr);
	}
	m_pipelines.clear();
	m_boundPipeline = VK_NULL_HANDLE;
}

VkInstance OvRendering::Context::Driver::GetVkInstance() const { return m_instance; }
VkPhysicalDevice OvRendering::Context::Driver::GetVkPhysicalDevice() const { return m_physicalDevice; }
VkDevice OvRendering::Context::Driver::GetVkDevice() const { return m_device; }
VkQueue OvRendering::Context::Driver::GetVkQueue() const { return m_queue; }
uint32_t OvRendering::Context::Driver::GetQueueFamily() const { return m_queueFamily; }
VkDescriptorPool OvRendering::Context::Driver::GetDescriptorPool() const { return m_descriptorPool; }
VkDescriptorSetLayout OvRendering::Context::Driver::GetGlobalSetLayout() const { return m_globalSetLayout; }
VkFormat OvRendering::Context::Driver::GetSwapchainFormat() const { return m_swapchainFormat; }
VkExtent2D OvRendering::Context::Driver::GetSwapchainExtent() const { return m_swapchainExtent; }
uint32_t OvRendering::Context::Driver::GetSwapchainImageCount() const { return static_cast<uint32_t>(m_swapchainImages.size()); }
uint32_t OvRendering::Context::Driver::GetCurrentFrameIndex() const { return m_currentFrame; }
bool OvRendering::Context::Driver::IsFrameRecording() const { return m_frameRecording; }

VkRenderPass OvRendering::Context::Driver::GetBackbufferRenderPass()
{
	return m_backbufferRenderPass;
}

VkImageView OvRendering::Context::Driver::GetCurrentBackbufferView()
{
	if (m_swapchainImageIndex >= m_swapchainImageViews.size())
		return VK_NULL_HANDLE;
	return m_swapchainImageViews[m_swapchainImageIndex];
}

void OvRendering::Context::Driver::RecreateSwapchainIfNeeded()
{
	if (!m_window)
		return;

	const auto [fbWidth, fbHeight] = m_window->GetFramebufferSize();
	if (fbWidth == m_swapchainExtent.width && fbHeight == m_swapchainExtent.height &&
		m_swapchain != VK_NULL_HANDLE)
		return;

	if (fbWidth == 0 || fbHeight == 0)
		return; // minimized: keep the old swapchain until a valid size is reported

	vkDeviceWaitIdle(m_device);
	DestroySwapchain();
	CreateSwapchain();
}

bool OvRendering::Context::Driver::BeginFrameIfNeeded()
{
	if (m_frameRecording)
		return true;

	if (m_device == VK_NULL_HANDLE || m_swapchain == VK_NULL_HANDLE)
		return false;

	RecreateSwapchainIfNeeded();

	if (m_swapchainExtent.width == 0 || m_swapchainExtent.height == 0)
		return false;

	auto& slot = m_frames[m_currentFrame];

	if (vkWaitForFences(m_device, 1, &slot.fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS)
		OVLOG_WARNING("Failed to wait for frame fence");

	VkResult result = vkAcquireNextImageKHR(
		m_device, m_swapchain, UINT64_MAX, slot.imageAvailable, VK_NULL_HANDLE, &m_swapchainImageIndex);

	if (result == VK_ERROR_OUT_OF_DATE_KHR)
	{
		RecreateSwapchainIfNeeded();
		if (m_swapchainExtent.width == 0 || m_swapchainExtent.height == 0)
			return false;
		result = vkAcquireNextImageKHR(
			m_device, m_swapchain, UINT64_MAX, slot.imageAvailable, VK_NULL_HANDLE, &m_swapchainImageIndex);
		if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
			return false;
	}
	else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
	{
		OVLOG_WARNING(std::format("Failed to acquire swapchain image ({})", static_cast<int>(result)));
		return false;
	}

	vkResetCommandBuffer(slot.commandBuffer, 0);

	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	if (vkBeginCommandBuffer(slot.commandBuffer, &beginInfo) != VK_SUCCESS)
		return false;

	m_frameRecording = true;
	m_frameSubmitted = false;
	m_boundPipeline = VK_NULL_HANDLE;
	m_currentRenderPass = VK_NULL_HANDLE;

	return true;
}

VkCommandBuffer OvRendering::Context::Driver::GetCommandBuffer()
{
	if (!BeginFrameIfNeeded())
		return VK_NULL_HANDLE;
	return m_frames[m_currentFrame].commandBuffer;
}

VkCommandBuffer OvRendering::Context::Driver::GetRecordCommandBuffer(bool& p_isFrameBuffer)
{
	if (m_frameRecording)
	{
		p_isFrameBuffer = true;
		return m_frames[m_currentFrame].commandBuffer;
	}
	p_isFrameBuffer = false;
	return VK_NULL_HANDLE;
}

void OvRendering::Context::Driver::ExecuteOneTimeCommands(const std::function<void(VkCommandBuffer)>& p_recorder)
{
	if (m_frameRecording)
	{
		p_recorder(m_frames[m_currentFrame].commandBuffer);
		return;
	}

	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.commandPool = m_oneTimePool;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = 1;

	VkCommandBuffer cmd = VK_NULL_HANDLE;
	if (vkAllocateCommandBuffers(m_device, &allocInfo, &cmd) != VK_SUCCESS)
		return;

	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(cmd, &beginInfo);

	p_recorder(cmd);

	vkEndCommandBuffer(cmd);

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	VkFence fence = VK_NULL_HANDLE;
	vkCreateFence(m_device, &fenceInfo, nullptr, &fence);

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &cmd;

	vkQueueSubmit(m_queue, 1, &submitInfo, fence);
	vkWaitForFences(m_device, 1, &fence, VK_TRUE, UINT64_MAX);

	vkDestroyFence(m_device, fence, nullptr);
	vkFreeCommandBuffers(m_device, m_oneTimePool, 1, &cmd);
}

void OvRendering::Context::Driver::SubmitAndWait()
{
	if (!m_frameRecording)
		return;

	EndCurrentRenderPass();

	auto& slot = m_frames[m_currentFrame];
	const VkCommandBuffer cmd = slot.commandBuffer;

	OVASSERT(vkEndCommandBuffer(cmd) == VK_SUCCESS, "Failed to end command buffer (early submit)");

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &cmd;

	if (!m_frameSubmitted)
	{
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = &slot.imageAvailable;
		static constexpr VkPipelineStageFlags kWaitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		submitInfo.pWaitDstStageMask = &kWaitStage;
	}

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	VkFence fence = VK_NULL_HANDLE;
	vkCreateFence(m_device, &fenceInfo, nullptr, &fence);

	if (vkQueueSubmit(m_queue, 1, &submitInfo, fence) == VK_SUCCESS)
		vkWaitForFences(m_device, 1, &fence, VK_TRUE, UINT64_MAX);
	vkDestroyFence(m_device, fence, nullptr);

	m_frameSubmitted = true;

	// Resume recording into a fresh command buffer for the rest of the frame
	const VkCommandBuffer oldCmd = slot.commandBuffer;
	vkResetCommandBuffer(oldCmd, 0);
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	vkBeginCommandBuffer(oldCmd, &beginInfo);
	m_boundPipeline = VK_NULL_HANDLE;
	m_currentRenderPass = VK_NULL_HANDLE;
}

void OvRendering::Context::Driver::OnFrameCompleted()
{
	ZoneScoped;

	if (!m_frameRecording)
	{
		m_currentFrame = (m_currentFrame + 1) % kFramesInFlight;
		return;
	}

	EndCurrentRenderPass();

	auto& slot = m_frames[m_currentFrame];
	const VkCommandBuffer cmd = slot.commandBuffer;

	OVASSERT(vkEndCommandBuffer(cmd) == VK_SUCCESS, "Failed to end frame command buffer");

	vkResetFences(m_device, 1, &slot.fence);

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &cmd;
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &slot.renderFinished;

	if (!m_frameSubmitted)
	{
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = &slot.imageAvailable;
		static constexpr VkPipelineStageFlags kWaitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
		submitInfo.pWaitDstStageMask = &kWaitStage;
	}

	const VkResult submitResult = vkQueueSubmit(m_queue, 1, &submitInfo, slot.fence);
	OVASSERT(submitResult == VK_SUCCESS, std::format("vkQueueSubmit failed ({})", static_cast<int>(submitResult)));

	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &slot.renderFinished;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &m_swapchain;
	presentInfo.pImageIndices = &m_swapchainImageIndex;

	const VkResult presentResult = vkQueuePresentKHR(m_queue, &presentInfo);
	if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR)
	{
		// Recreated lazily at the next BeginFrameIfNeeded()
		m_swapchainExtent = { 0, 0 };
	}

	m_frameRecording = false;
	m_frameSubmitted = false;
	m_activeProgram = nullptr;
	m_activeMaterialSet = VK_NULL_HANDLE;
	m_renderTarget = nullptr;
	m_currentRenderPass = VK_NULL_HANDLE;
	m_clearColor = m_clearDepth = m_clearStencil = false;

	m_currentFrame = (m_currentFrame + 1) % kFramesInFlight;
}

void OvRendering::Context::Driver::SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height)
{
	m_viewportX = p_x;
	m_viewportY = p_y;
	m_viewportWidth = p_width;
	m_viewportHeight = p_height;

	if (m_frameRecording && m_currentRenderPass != VK_NULL_HANDLE)
	{
		VkViewport viewport{};
		viewport.x = static_cast<float>(p_x);
		viewport.y = static_cast<float>(p_y);
		viewport.width = static_cast<float>(p_width);
		viewport.height = static_cast<float>(p_height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(m_frames[m_currentFrame].commandBuffer, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { static_cast<int32_t>(p_x), static_cast<int32_t>(p_y) };
		scissor.extent = { p_width, p_height };
		vkCmdSetScissor(m_frames[m_currentFrame].commandBuffer, 0, 1, &scissor);
	}
}

void OvRendering::Context::Driver::Clear(
	bool p_colorBuffer,
	bool p_depthBuffer,
	bool p_stencilBuffer,
	const OvMaths::FVector4& p_color
)
{
	m_clearColor = p_colorBuffer;
	m_clearDepth = p_depthBuffer;
	m_clearStencil = p_stencilBuffer;
	m_clearColorValue = p_color;

	if (m_frameRecording && m_currentRenderPass != VK_NULL_HANDLE)
	{
		ApplyPendingClears(m_frames[m_currentFrame].commandBuffer, m_renderTarget);
	}
}

void OvRendering::Context::Driver::ApplyPendingClears(VkCommandBuffer p_cmd, const Graphics::Framebuffer* p_target)
{
	const VkFormat colorFormat = p_target ? p_target->GetColorFormat() : m_swapchainFormat;
	const bool hasColor = colorFormat != VK_FORMAT_UNDEFINED;
	const bool hasDepth = p_target ? p_target->HasDepthAttachment() : false;

	VkExtent2D extent{};
	if (p_target)
	{
		const auto [w, h] = p_target->GetSize();
		extent = { w, h };
	}
	else
	{
		extent = m_swapchainExtent;
	}

	std::vector<VkClearAttachment> attachments;
	std::vector<VkClearRect> rects;
	VkRect2D fullRect{};
	fullRect.extent = extent;

	uint32_t colorIndex = 0;
	if (hasColor && m_clearColor)
	{
		VkClearAttachment attachment{};
		attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		attachment.colorAttachment = colorIndex;
		attachment.clearValue.color = { m_clearColorValue.x, m_clearColorValue.y, m_clearColorValue.z, m_clearColorValue.w };
		attachments.push_back(attachment);
		VkClearRect rect{};
		rect.rect = fullRect;
		rect.baseArrayLayer = 0;
		rect.layerCount = 1;
		rects.push_back(rect);
	}

	if (hasDepth && (m_clearDepth || m_clearStencil))
	{
		VkClearAttachment attachment{};
		attachment.aspectMask = 0;
		if (m_clearDepth)
			attachment.aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
		if (m_clearStencil)
			attachment.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
		attachment.colorAttachment = colorIndex + (hasColor ? 1u : 0u);
		attachment.clearValue.depthStencil = { 1.0f, 0 };
		attachments.push_back(attachment);
		VkClearRect rect{};
		rect.rect = fullRect;
		rect.baseArrayLayer = 0;
		rect.layerCount = 1;
		rects.push_back(rect);
	}

	if (!attachments.empty())
		vkCmdClearAttachments(p_cmd, static_cast<uint32_t>(attachments.size()), attachments.data(),
			static_cast<uint32_t>(rects.size()), rects.data());

	m_clearColor = m_clearDepth = m_clearStencil = false;
}

void OvRendering::Context::Driver::SetRenderTarget(Graphics::Framebuffer* p_framebuffer)
{
	if (m_renderTarget == p_framebuffer)
		return;

	EndCurrentRenderPass();
	m_renderTarget = p_framebuffer;
	// A clear requested before binding belongs to the previous target
	m_clearColor = m_clearDepth = m_clearStencil = false;
}

void OvRendering::Context::Driver::ClearRenderTarget(Graphics::Framebuffer* p_framebuffer)
{
	if (m_renderTarget == p_framebuffer)
	{
		EndCurrentRenderPass();
		m_renderTarget = nullptr;
	}
}

OvRendering::Graphics::Framebuffer* OvRendering::Context::Driver::GetRenderTarget() const
{
	return m_renderTarget;
}

void OvRendering::Context::Driver::EndCurrentRenderPass()
{
	if (m_currentRenderPass == VK_NULL_HANDLE)
		return;

	if (m_frameRecording)
	{
		// Update tracked layouts of the finished render pass attachments
		if (m_renderTarget)
		{
			if (auto* colorTex = m_renderTarget->GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::COLOR))
				colorTex->MarkRenderedTo();
			if (auto* depthTex = m_renderTarget->GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::DEPTH))
				depthTex->MarkRenderedTo();
		}
		else
		{
			m_swapchainLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
		}
		vkCmdEndRenderPass(m_frames[m_currentFrame].commandBuffer);
	}

	m_currentRenderPass = VK_NULL_HANDLE;
	m_boundPipeline = VK_NULL_HANDLE;
}

void OvRendering::Context::Driver::EnsureRenderPassStarted()
{
	if (m_currentRenderPass != VK_NULL_HANDLE)
		return;

	VkCommandBuffer cmd = GetCommandBuffer();
	if (cmd == VK_NULL_HANDLE)
		return;

	if (m_renderTarget)
	{
		const VkRenderPass renderPass = m_renderTarget->GetRenderPass();
		const VkFramebuffer framebuffer = m_renderTarget->GetVkFramebuffer();
		if (renderPass == VK_NULL_HANDLE || framebuffer == VK_NULL_HANDLE)
			return;

		// Bring color attachment to SHADER_READ_ONLY (render pass initial layout)
		if (auto* colorTex = m_renderTarget->GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::COLOR))
		{
			if (colorTex->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
				colorTex->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);
		}
		if (auto* depthTex = m_renderTarget->GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::DEPTH))
		{
			if (depthTex->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
				depthTex->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
		}

		const auto [w, h] = m_renderTarget->GetSize();

		VkRenderPassBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		beginInfo.renderPass = renderPass;
		beginInfo.framebuffer = framebuffer;
		beginInfo.renderArea.extent = { w, h };

		vkCmdBeginRenderPass(cmd, &beginInfo, VK_SUBPASS_CONTENTS_INLINE);
		m_currentRenderPass = renderPass;

		ApplyViewportAndScissor(cmd, { w, h });
	}
	else
	{
		// Backbuffer
		if (m_swapchainExtent.width == 0 || m_swapchainExtent.height == 0)
			return;

		TransitionImage(cmd, m_swapchainImages[m_swapchainImageIndex], GetSwapchainTrackedLayout(),
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1);
		SetSwapchainTrackedLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

const VkFramebuffer framebuffer = m_backbufferFramebuffers[m_swapchainImageIndex];

		VkRenderPassBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		beginInfo.renderPass = m_backbufferRenderPass;
		beginInfo.framebuffer = framebuffer;
		beginInfo.renderArea.extent = m_swapchainExtent;

		vkCmdBeginRenderPass(cmd, &beginInfo, VK_SUBPASS_CONTENTS_INLINE);
		m_currentRenderPass = m_backbufferRenderPass;

		ApplyViewportAndScissor(cmd, m_swapchainExtent);
	}

	ApplyPendingClears(cmd, m_renderTarget);
}

void OvRendering::Context::Driver::ApplyViewportAndScissor(VkCommandBuffer p_cmd, VkExtent2D p_extent)
{
	VkViewport viewport{};
	viewport.x = static_cast<float>(m_viewportX);
	viewport.y = static_cast<float>(m_viewportY);
	viewport.width = static_cast<float>(m_viewportWidth > 0 ? m_viewportWidth : p_extent.width);
	viewport.height = static_cast<float>(m_viewportHeight > 0 ? m_viewportHeight : p_extent.height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;
	vkCmdSetViewport(p_cmd, 0, 1, &viewport);

	VkRect2D scissor{};
	scissor.offset = { static_cast<int32_t>(viewport.x), static_cast<int32_t>(viewport.y) };
	scissor.extent = { static_cast<uint32_t>(viewport.width), static_cast<uint32_t>(viewport.height) };
	vkCmdSetScissor(p_cmd, 0, 1, &scissor);
}

VkImageLayout OvRendering::Context::Driver::GetSwapchainTrackedLayout() const
{
	return m_swapchainLayout;
}

void OvRendering::Context::Driver::SetSwapchainTrackedLayout(VkImageLayout p_layout)
{
	m_swapchainLayout = p_layout;
}

void OvRendering::Context::Driver::TransitionImage(
	VkCommandBuffer p_cmd,
	VkImage p_image,
	VkImageLayout p_oldLayout,
	VkImageLayout p_newLayout,
	VkImageAspectFlags p_aspectMask,
	uint32_t p_mipLevels,
	uint32_t p_layerCount
)
{
	if (p_oldLayout == p_newLayout)
		return;

	VkImageMemoryBarrier barrier{};
	barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	barrier.oldLayout = p_oldLayout;
	barrier.newLayout = p_newLayout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = p_image;
	barrier.subresourceRange.aspectMask = p_aspectMask;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = p_mipLevels;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = p_layerCount;

	barrier.srcAccessMask = GetSrcAccessMask(p_oldLayout);
	barrier.dstAccessMask = GetDstAccessMask(p_newLayout);

	const VkPipelineStageFlags srcStage = GetSrcStage(p_oldLayout);
	const VkPipelineStageFlags dstStage = GetDstStage(p_newLayout);

	vkCmdPipelineBarrier(p_cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

VkAccessFlags OvRendering::Context::Driver::GetSrcAccessMask(VkImageLayout p_layout)
{
	switch (p_layout)
	{
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:			return VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:	return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:			return VK_ACCESS_SHADER_READ_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:				return VK_ACCESS_TRANSFER_READ_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:				return VK_ACCESS_TRANSFER_WRITE_BIT;
	default:													return 0;
	}
}

VkAccessFlags OvRendering::Context::Driver::GetDstAccessMask(VkImageLayout p_layout)
{
	switch (p_layout)
	{
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:			return VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:	return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:			return VK_ACCESS_SHADER_READ_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:				return VK_ACCESS_TRANSFER_READ_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:				return VK_ACCESS_TRANSFER_WRITE_BIT;
	case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:					return 0;
	default:													return 0;
	}
}

VkPipelineStageFlags OvRendering::Context::Driver::GetSrcStage(VkImageLayout p_layout)
{
	switch (p_layout)
	{
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:			return VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:	return VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:			return VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:				return VK_PIPELINE_STAGE_TRANSFER_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:				return VK_PIPELINE_STAGE_TRANSFER_BIT;
	default:													return VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
	}
}

VkPipelineStageFlags OvRendering::Context::Driver::GetDstStage(VkImageLayout p_layout)
{
	switch (p_layout)
	{
	case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:			return VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:	return VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
	case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:			return VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:				return VK_PIPELINE_STAGE_TRANSFER_BIT;
	case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:				return VK_PIPELINE_STAGE_TRANSFER_BIT;
	case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:					return VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
	default:													return VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
	}
}

VkRenderPass OvRendering::Context::Driver::CreateFramebufferRenderPass(VkFormat p_colorFormat, VkFormat p_depthFormat)
{
	const uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(p_colorFormat)) << 32) |
		static_cast<uint32_t>(p_depthFormat);
	if (auto it = m_framebufferRenderPasses.find(key); it != m_framebufferRenderPasses.end())
		return it->second;

	std::vector<VkAttachmentDescription> attachments;
	std::vector<VkAttachmentReference> colorRefs;
	std::optional<VkAttachmentReference> depthRef;

	if (p_colorFormat != VK_FORMAT_UNDEFINED)
	{
		VkAttachmentDescription color{};
		color.format = p_colorFormat;
		color.samples = VK_SAMPLE_COUNT_1_BIT;
		color.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
		color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		color.initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		color.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments.push_back(color);

		VkAttachmentReference ref{};
		ref.attachment = 0;
		ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorRefs.push_back(ref);
	}

	if (p_depthFormat != VK_FORMAT_UNDEFINED)
	{
		VkAttachmentDescription depth{};
		depth.format = p_depthFormat;
		depth.samples = VK_SAMPLE_COUNT_1_BIT;
		depth.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		depth.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
		depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		depth.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		attachments.push_back(depth);

		VkAttachmentReference ref{};
		ref.attachment = static_cast<uint32_t>(attachments.size() - 1);
		ref.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
		depthRef = ref;
	}

	VkSubpassDescription subpass{};
	subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
	subpass.colorAttachmentCount = static_cast<uint32_t>(colorRefs.size());
	subpass.pColorAttachments = colorRefs.empty() ? nullptr : colorRefs.data();
	if (depthRef)
		subpass.pDepthStencilAttachment = &(*depthRef);

	std::array<VkSubpassDependency, 2> deps{};
	deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
	deps[0].dstSubpass = 0;
	deps[0].srcStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	deps[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
	deps[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
	deps[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	deps[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
	deps[1].srcSubpass = 0;
	deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
	deps[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
	deps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	deps[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
	deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
	deps[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

	VkRenderPassCreateInfo rpInfo{};
	rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
	rpInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
	rpInfo.pAttachments = attachments.data();
	rpInfo.subpassCount = 1;
	rpInfo.pSubpasses = &subpass;
	rpInfo.dependencyCount = static_cast<uint32_t>(deps.size());
	rpInfo.pDependencies = deps.data();

	VkRenderPass renderPass = VK_NULL_HANDLE;
	OVASSERT(vkCreateRenderPass(m_device, &rpInfo, nullptr, &renderPass) == VK_SUCCESS,
		"Failed to create framebuffer render pass");

	m_framebufferRenderPasses.emplace(key, renderPass);
	return renderPass;
}

void OvRendering::Context::Driver::BlitFramebufferToBackbuffer(Graphics::Framebuffer& p_framebuffer)
{
	auto* srcTexture = p_framebuffer.GetAttachment<Graphics::Texture>(Types::EFramebufferAttachment::COLOR);
	if (!srcTexture || !srcTexture->IsValid())
		return;

	VkCommandBuffer cmd = GetCommandBuffer();
	if (cmd == VK_NULL_HANDLE)
		return;

	EndCurrentRenderPass();

	// Source -> TRANSFER_SRC
	if (srcTexture->GetLayout() != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL)
		srcTexture->TransitionLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);

	// Swapchain -> TRANSFER_DST
	const VkImage dstImage = m_swapchainImages[m_swapchainImageIndex];
	TransitionImage(cmd, dstImage, GetSwapchainTrackedLayout(),
		VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1);
	SetSwapchainTrackedLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

	const auto [srcWidth, srcHeight] = p_framebuffer.GetSize();
	const VkExtent2D dstExtent = m_swapchainExtent;

	VkImageBlit blit{};
	blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	blit.srcSubresource.mipLevel = 0;
	blit.srcSubresource.baseArrayLayer = 0;
	blit.srcSubresource.layerCount = 1;
	blit.srcOffsets[0] = { 0, 0, 0 };
	blit.srcOffsets[1] = { static_cast<int32_t>(srcWidth), static_cast<int32_t>(srcHeight), 1 };
	blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	blit.dstSubresource.mipLevel = 0;
	blit.dstSubresource.baseArrayLayer = 0;
	blit.dstSubresource.layerCount = 1;
	blit.dstOffsets[0] = { 0, 0, 0 };
	blit.dstOffsets[1] = { static_cast<int32_t>(dstExtent.width), static_cast<int32_t>(dstExtent.height), 1 };

	// Choose filter: LINEAR blit requires format support
	VkFilter filter = VK_FILTER_NEAREST;
	VkFormatProperties srcProps{};
	vkGetPhysicalDeviceFormatProperties(m_physicalDevice, srcTexture->GetVkFormat(), &srcProps);
	VkFormatProperties dstProps{};
	vkGetPhysicalDeviceFormatProperties(m_physicalDevice, m_swapchainFormat, &dstProps);
	if ((srcProps.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) &&
		(dstProps.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) &&
		(srcProps.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) &&
		(dstProps.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT))
	{
		filter = (srcWidth != dstExtent.width || srcHeight != dstExtent.height) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
	}

	vkCmdBlitImage(cmd,
		srcTexture->GetVkImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
		dstImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		1, &blit, filter);

	// Source back -> SHADER_READ_ONLY
	srcTexture->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT);

	// Swapchain -> COLOR_ATTACHMENT (ready for further rendering, e.g. ImGui)
	TransitionImage(cmd, dstImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1);
	SetSwapchainTrackedLayout(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

void OvRendering::Context::Driver::SetActiveProgram(Graphics::ShaderProgram* p_program, VkDescriptorSet p_materialSet)
{
	m_activeProgram = p_program;
	m_activeMaterialSet = p_materialSet;
}

void OvRendering::Context::Driver::BindDescriptorSets(VkCommandBuffer p_cmd, Graphics::ShaderProgram* p_program, VkDescriptorSet p_materialSet)
{
	std::array<VkDescriptorSet, 2> sets{ p_materialSet, m_globalDescriptorSets[m_currentFrame] };
	vkCmdBindDescriptorSets(p_cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
		p_program->GetPipelineLayout(), 0, static_cast<uint32_t>(sets.size()), sets.data(), 0, nullptr);
}

uint32_t OvRendering::Context::Driver::FindMemoryType(uint32_t p_typeFilter, VkMemoryPropertyFlags p_properties) const
{
	VkPhysicalDeviceMemoryProperties memProps{};
	vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &memProps);

	for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
	{
		if ((p_typeFilter & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & p_properties) == p_properties)
			return i;
	}

	OVASSERT(false, "Failed to find suitable memory type");
	return 0;
}

void OvRendering::Context::Driver::CreateHostVisibleBuffer(
	VkDeviceSize p_size,
	VkBufferUsageFlags p_usage,
	VkBuffer& p_buffer,
	VkDeviceMemory& p_memory,
	void*& p_mapped
)
{
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = p_size;
	bufferInfo.usage = p_usage;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	OVASSERT(vkCreateBuffer(m_device, &bufferInfo, nullptr, &p_buffer) == VK_SUCCESS,
		"Failed to create Vulkan buffer");

	VkMemoryRequirements memReq{};
	vkGetBufferMemoryRequirements(m_device, p_buffer, &memReq);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memReq.size;
	allocInfo.memoryTypeIndex = FindMemoryType(memReq.memoryTypeBits,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	OVASSERT(vkAllocateMemory(m_device, &allocInfo, nullptr, &p_memory) == VK_SUCCESS,
		"Failed to allocate Vulkan buffer memory");

	vkBindBufferMemory(m_device, p_buffer, p_memory, 0);
	vkMapMemory(m_device, p_memory, 0, p_size, 0, &p_mapped);
}

void OvRendering::Context::Driver::UploadGlobalBuffer(
	uint32_t p_binding,
	VkDescriptorType p_type,
	const void* p_data,
	uint64_t p_size
)
{
	auto& binding = m_globalBindings[p_binding];
	binding.type = p_type;
	binding.persistentBuffer = nullptr;

	const uint32_t slot = m_currentFrame;

	// Wait until the GPU is done with this slot's previous frame before overwriting.
	if (binding.slotBuffers[slot] != VK_NULL_HANDLE)
	{
		auto& prevSlot = m_frames[slot];
		if (vkGetFenceStatus(m_device, prevSlot.fence) != VK_SUCCESS)
			vkWaitForFences(m_device, 1, &prevSlot.fence, VK_TRUE, UINT64_MAX);
	}

	if (binding.slotBuffers[slot] == VK_NULL_HANDLE || binding.slotSizes[slot] < p_size)
	{
		if (binding.slotBuffers[slot] != VK_NULL_HANDLE)
			vkDestroyBuffer(m_device, binding.slotBuffers[slot], nullptr);
		if (binding.slotMemories[slot] != VK_NULL_HANDLE)
			vkFreeMemory(m_device, binding.slotMemories[slot], nullptr);

		VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
		usage |= (p_type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) ?
			VK_BUFFER_USAGE_STORAGE_BUFFER_BIT : VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;

		CreateHostVisibleBuffer(p_size, usage,
			binding.slotBuffers[slot], binding.slotMemories[slot], binding.slotMapped[slot]);
		binding.slotSizes[slot] = p_size;
	}

	if (p_data && p_size > 0)
		std::memcpy(binding.slotMapped[slot], p_data, static_cast<size_t>(p_size));

	// Update the current slot's global descriptor set
	VkDescriptorBufferInfo bufferInfo{};
	bufferInfo.buffer = binding.slotBuffers[slot];
	bufferInfo.offset = 0;
	bufferInfo.range = p_size;

	VkWriteDescriptorSet write{};
	write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	write.dstSet = m_globalDescriptorSets[slot];
	write.dstBinding = p_binding;
	write.dstArrayElement = 0;
	write.descriptorType = p_type;
	write.descriptorCount = 1;
	write.pBufferInfo = &bufferInfo;

	vkUpdateDescriptorSets(m_device, 1, &write, 0, nullptr);
}

void OvRendering::Context::Driver::RegisterGlobalBuffer(uint32_t p_binding, VkDescriptorType p_type, Graphics::Buffer* p_buffer)
{
	auto& binding = m_globalBindings[p_binding];
	binding.type = p_type;
	binding.persistentBuffer = p_buffer;

	if (!p_buffer || p_buffer->GetVkBuffer() == VK_NULL_HANDLE)
		return;

	VkDescriptorBufferInfo bufferInfo{};
	bufferInfo.buffer = p_buffer->GetVkBuffer();
	bufferInfo.offset = 0;
	bufferInfo.range = p_buffer->GetSize();

	for (uint32_t i = 0; i < kFramesInFlight; ++i)
	{
		VkWriteDescriptorSet write{};
		write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		write.dstSet = m_globalDescriptorSets[i];
		write.dstBinding = p_binding;
		write.dstArrayElement = 0;
		write.descriptorType = p_type;
		write.descriptorCount = 1;
		write.pBufferInfo = &bufferInfo;
		vkUpdateDescriptorSets(m_device, 1, &write, 0, nullptr);
	}
}

void OvRendering::Context::Driver::UnregisterGlobalBuffer(uint32_t p_binding, Graphics::Buffer* p_buffer)
{
	auto it = m_globalBindings.find(p_binding);
	if (it != m_globalBindings.end() && it->second.persistentBuffer == p_buffer)
		it->second.persistentBuffer = nullptr;
}

VkPipeline OvRendering::Context::Driver::GetOrCreatePipeline(
	Graphics::ShaderProgram& p_program,
	const Data::PipelineState& p_pso,
	const Graphics::VertexArray& p_vertexArray,
	Types::EPrimitiveMode p_primitiveMode,
	VkRenderPass p_renderPass
)
{
	// Build cache key
	std::string key;
	key.reserve(64);
	key.append(reinterpret_cast<const char*>(&p_program), sizeof(void*));
	key.append(reinterpret_cast<const char*>(&p_renderPass), sizeof(void*));
	key.append(reinterpret_cast<const char*>(p_pso._bytes), sizeof(p_pso._bytes));
	key.append(reinterpret_cast<const char*>(&p_primitiveMode), sizeof(p_primitiveMode));
	const auto& attributes = p_vertexArray.GetAttributes();
	for (const auto& attr : attributes)
	{
		key.append(reinterpret_cast<const char*>(&attr.location), sizeof(attr.location));
		key.append(reinterpret_cast<const char*>(&attr.binding), sizeof(attr.binding));
		key.append(reinterpret_cast<const char*>(&attr.format), sizeof(attr.format));
		key.append(reinterpret_cast<const char*>(&attr.offset), sizeof(attr.offset));
		key.append(reinterpret_cast<const char*>(&attr.stride), sizeof(attr.stride));
		key.append(reinterpret_cast<const char*>(&attr.divisor), sizeof(attr.divisor));
	}

	if (auto it = m_pipelines.find(key); it != m_pipelines.end())
		return it->second;

	// Vertex input
	std::vector<VkVertexInputBindingDescription> bindingDescs;
	std::vector<VkVertexInputAttributeDescription> attributeDescs;
	{
		std::unordered_map<uint32_t, const Graphics::VertexArray::AttributeDesc*> bindingSource;
		for (const auto& attr : attributes)
		{
			VkVertexInputAttributeDescription desc{};
			desc.location = attr.location;
			desc.binding = attr.binding;
			desc.format = attr.format;
			desc.offset = attr.offset;
			attributeDescs.push_back(desc);
			bindingSource.emplace(attr.binding, &attr);
		}
		for (const auto& [binding, attr] : bindingSource)
		{
			VkVertexInputBindingDescription desc{};
			desc.binding = binding;
			desc.stride = attr->stride;
			desc.inputRate = attr->divisor > 0 ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX;
			bindingDescs.push_back(desc);
		}
	}

	VkPipelineVertexInputStateCreateInfo vertexInput{};
	vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	vertexInput.vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescs.size());
	vertexInput.pVertexBindingDescriptions = bindingDescs.empty() ? nullptr : bindingDescs.data();
	vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescs.size());
	vertexInput.pVertexAttributeDescriptions = attributeDescs.empty() ? nullptr : attributeDescs.data();

	VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
	inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	inputAssembly.topology = Utils::ToVkPrimitiveTopology(p_primitiveMode);
	inputAssembly.primitiveRestartEnable = VK_FALSE;

	std::array<VkDynamicState, 2> dynamicStates{ VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo dynamicState{};
	dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
	dynamicState.pDynamicStates = dynamicStates.data();

	VkPipelineViewportStateCreateInfo viewportState{};
	viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	VkPipelineRasterizationStateCreateInfo rasterizer{};
	rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizer.depthClampEnable = VK_FALSE;
	rasterizer.rasterizerDiscardEnable = VK_FALSE;
	rasterizer.polygonMode = Utils::ToVkPolygonMode(p_pso.rasterizationMode);
	rasterizer.lineWidth = static_cast<float>(1u << p_pso.lineWidthPow2);
	rasterizer.cullMode = p_pso.culling ? Utils::ToVkCullMode(p_pso.cullFace) : 0;
	// The projection matrix flips Y (see Camera), which reverses winding.
	rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
	rasterizer.depthBiasEnable = VK_FALSE;

	VkPipelineMultisampleStateCreateInfo multisample{};
	multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisample.sampleShadingEnable = VK_FALSE;

	// Depth/stencil
	VkPipelineDepthStencilStateCreateInfo depthStencil{};
	depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencil.depthTestEnable = p_pso.depthTest ? VK_TRUE : VK_FALSE;
	depthStencil.depthWriteEnable = p_pso.depthWriting ? VK_TRUE : VK_FALSE;
	depthStencil.depthCompareOp = Utils::ToVkCompareOp(p_pso.depthFunc);
	depthStencil.depthBoundsTestEnable = VK_FALSE;
	depthStencil.stencilTestEnable = p_pso.stencilTest ? VK_TRUE : VK_FALSE;
	depthStencil.front.failOp = Utils::ToVkStencilOp(p_pso.stencilOpFail);
	depthStencil.front.passOp = Utils::ToVkStencilOp(p_pso.bothOpFail);
	depthStencil.front.depthFailOp = Utils::ToVkStencilOp(p_pso.depthOpFail);
	depthStencil.front.compareOp = Utils::ToVkCompareOp(p_pso.stencilFuncOp);
	depthStencil.front.compareMask = p_pso.stencilFuncMask;
	depthStencil.front.writeMask = p_pso.stencilWriteMask;
	depthStencil.front.reference = p_pso.stencilFuncRef;
	depthStencil.back = depthStencil.front;

	// Color blending (attachment count depends on the render pass)
	uint32_t colorAttachmentCount = 0;
	{
		VkRenderPass renderPassToQuery = p_renderPass;
		(void)renderPassToQuery;
		// Infer from the program-independent render pass: query via a temporary blend state sized by attachment descriptions is not
		// available; use the render target / backbuffer knowledge instead.
		if (m_renderTarget)
			colorAttachmentCount = m_renderTarget->HasColorAttachment() ? 1 : 0;
		else
			colorAttachmentCount = 1;
	}

	VkPipelineColorBlendAttachmentState blendAttachment{};
	blendAttachment.colorWriteMask = static_cast<VkColorComponentFlags>(p_pso.colorWriting.mask);
	if (p_pso.blending)
	{
		blendAttachment.blendEnable = VK_TRUE;
		blendAttachment.srcColorBlendFactor = Utils::ToVkBlendFactor(p_pso.blendingSrcFactor);
		blendAttachment.dstColorBlendFactor = Utils::ToVkBlendFactor(p_pso.blendingDestFactor);
		blendAttachment.colorBlendOp = Utils::ToVkBlendOp(p_pso.blendingEquation);
		blendAttachment.srcAlphaBlendFactor = blendAttachment.srcColorBlendFactor;
		blendAttachment.dstAlphaBlendFactor = blendAttachment.dstColorBlendFactor;
		blendAttachment.alphaBlendOp = blendAttachment.colorBlendOp;
	}
	else
	{
		blendAttachment.blendEnable = VK_FALSE;
	}

	VkPipelineColorBlendStateCreateInfo colorBlend{};
	colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlend.attachmentCount = colorAttachmentCount;
	colorBlend.pAttachments = colorAttachmentCount > 0 ? &blendAttachment : nullptr;

	std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages{};
	uint32_t stageCount = 0;
	if (p_program.GetVertexModule() != VK_NULL_HANDLE)
	{
		auto& stage = shaderStages[stageCount++];
		stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stage.stage = VK_SHADER_STAGE_VERTEX_BIT;
		stage.module = p_program.GetVertexModule();
		stage.pName = "main";
	}
	if (p_program.GetFragmentModule() != VK_NULL_HANDLE)
	{
		auto& stage = shaderStages[stageCount++];
		stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		stage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
		stage.module = p_program.GetFragmentModule();
		stage.pName = "main";
	}

	VkGraphicsPipelineCreateInfo pipelineInfo{};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.stageCount = stageCount;
	pipelineInfo.pStages = shaderStages.data();
	pipelineInfo.pVertexInputState = &vertexInput;
	pipelineInfo.pInputAssemblyState = &inputAssembly;
	pipelineInfo.pViewportState = &viewportState;
	pipelineInfo.pRasterizationState = &rasterizer;
	pipelineInfo.pMultisampleState = &multisample;
	pipelineInfo.pDepthStencilState = &depthStencil;
	pipelineInfo.pColorBlendState = &colorBlend;
	pipelineInfo.pDynamicState = &dynamicState;
	pipelineInfo.layout = p_program.GetPipelineLayout();
	pipelineInfo.renderPass = p_renderPass;
	pipelineInfo.subpass = 0;

	VkPipeline pipeline = VK_NULL_HANDLE;
	const VkResult result = vkCreateGraphicsPipelines(m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
	OVASSERT(result == VK_SUCCESS,
		std::format("Failed to create Vulkan graphics pipeline ({})", static_cast<int>(result)));

	m_pipelines.emplace(std::move(key), pipeline);
	return pipeline;
}

void OvRendering::Context::Driver::Draw(
	Data::PipelineState p_pso,
	const Resources::IMesh& p_mesh,
	Types::EPrimitiveMode p_primitiveMode,
	uint32_t p_instances
)
{
	ZoneScoped;

	if (p_instances == 0)
		return;

	const auto* vertexArray = p_mesh.GetVertexArray();
	if (!vertexArray)
		return;

	VkCommandBuffer cmd = GetCommandBuffer();
	if (cmd == VK_NULL_HANDLE)
		return;

	EnsureRenderPassStarted();
	if (m_currentRenderPass == VK_NULL_HANDLE)
		return;

	if (!m_activeProgram)
	{
		OVLOG_WARNING("Driver::Draw called without a bound material program");
		return;
	}

	VkPipeline pipeline = GetOrCreatePipeline(*m_activeProgram, p_pso, *vertexArray, p_primitiveMode, m_currentRenderPass);
	if (pipeline != m_boundPipeline)
	{
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
		m_boundPipeline = pipeline;
	}

	BindDescriptorSets(cmd, m_activeProgram, m_activeMaterialSet);

	// Vertex buffers
	const auto& attributes = vertexArray->GetAttributes();
	std::unordered_map<uint32_t, VkBuffer> buffers;
	std::unordered_map<uint32_t, VkDeviceSize> offsets;
	for (const auto& attr : attributes)
	{
		if (!buffers.contains(attr.binding))
		{
			buffers.emplace(attr.binding, vertexArray->GetVkVertexBuffer(attr.binding));
			offsets.emplace(attr.binding, vertexArray->GetVkVertexOffset(attr.binding));
		}
	}
	for (const auto& [binding, buffer] : buffers)
	{
		if (buffer == VK_NULL_HANDLE)
			continue;
		const VkDeviceSize offset = offsets[binding];
		vkCmdBindVertexBuffers(cmd, binding, 1, &buffer, &offset);
	}

	const uint32_t indexCount = p_mesh.GetIndexCount();
	const uint32_t vertexCount = p_mesh.GetVertexCount();

	if (indexCount > 0)
	{
		if (auto* indexBuffer = vertexArray->GetIndexBuffer())
		{
			if (indexBuffer->GetVkBuffer() != VK_NULL_HANDLE)
				vkCmdBindIndexBuffer(cmd, indexBuffer->GetVkBuffer(), 0, VK_INDEX_TYPE_UINT32);
		}
		if (p_instances == 1)
			vkCmdDrawIndexed(cmd, indexCount, 1, 0, 0, 0);
		else
			vkCmdDrawIndexed(cmd, indexCount, p_instances, 0, 0, 0);
	}
	else
	{
		if (p_instances == 1)
			vkCmdDraw(cmd, vertexCount, 1, 0, 0);
		else
			vkCmdDraw(cmd, vertexCount, p_instances, 0, 0);
	}
}

OvRendering::Data::PipelineState OvRendering::Context::Driver::CreatePipelineState() const
{
	return m_defaultPipelineState;
}

std::string_view OvRendering::Context::Driver::GetVendor() const
{
	return m_vendor;
}

std::string_view OvRendering::Context::Driver::GetHardware() const
{
	return m_hardware;
}

std::string_view OvRendering::Context::Driver::GetVersion() const
{
	return m_version;
}

std::string_view OvRendering::Context::Driver::GetShadingLanguageVersion() const
{
	return m_shadingLanguageVersion;
}
