#pragma once

#include "EngineCore.h"

namespace GameEngine::Core
{
	std::vector<const char*> EngineCore::queryRequiredExtensions()
	{
		uint32_t count = 0;
		const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&count);
		if (!glfwExtensions)
		{
			throw std::runtime_error("GLFW extensions is not available");
		}

		std::vector<const char*> extensions(glfwExtensions, glfwExtensions + count);

#ifndef NDEBUG
		extensions.push_back(vk::EXTDebugUtilsExtensionName);
#endif

		return extensions;
	}

#ifndef NDEBUG
	std::expected<void, std::string> EngineCore::checkValidationLayerSupport(const vk::raii::Context& context)
	{
		auto layers = context.enumerateInstanceLayerProperties();

		if (std::ranges::any_of(layers,
			[&context](const auto layer)
			{
				return std::string_view(layer.layerName) == "VK_LAYER_KHRONOS_validation";
			}))
			return {};
		return std::unexpected("Validation layers is not supported");
	}
#endif

	void EngineCore::initGLFWwindow()
	{
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

		GLFWwindow* rawWindow = glfwCreateWindow(
			this->getWindowWidth(), this->getWindowHeight(), "GameEngine", nullptr, nullptr);

		if (!rawWindow)
		{
			throw std::runtime_error("Failed to create GLFW window");
		}

		this->setGLFWwindow(rawWindow);
	}

	VKAPI_ATTR vk::Bool32 VKAPI_CALL Core::EngineCore::debugCallback(
		vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
		vk::DebugUtilsMessageTypeFlagsEXT messageTypes,
		const vk::DebugUtilsMessengerCallbackDataEXT* callbackData,
		void* userData)
	{
		if (messageSeverity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eError)
		{
			std::cerr << "[Vulkan Error] " << callbackData->pMessage << "\n";
		}
		else if (messageSeverity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning)
		{
			std::cerr << "[Vulkan Warning] " << callbackData->pMessage << "\n";
		}
		else if (messageSeverity & vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo)
		{
			std::cout << "[Vulkan Info] " << callbackData->pMessage << "\n";
		}
		else
		{
			std::cout << "[Vulkan Verbose] " << callbackData->pMessage << "\n";
		}
		return vk::False;
	}

	void EngineCore::createInstance(const vk::raii::Context& context)
	{
		try
		{
			uint32_t apiVersion = context.enumerateInstanceVersion();

			vk::ApplicationInfo appInfo(
				"GameEngine",
				VK_MAKE_VERSION(1, 0, 0),
				"Engine",
				VK_MAKE_VERSION(1, 0, 0),
				apiVersion
			);

			std::vector<const char*> extensions = EngineCore::queryRequiredExtensions();

			std::vector<const char*> ValidationsLayers;

#ifndef NDEBUG
			if (auto result = EngineCore::checkValidationLayerSupport(context); result.has_value())
			{
				ValidationsLayers.emplace_back("VK_LAYER_KHRONOS_validation");
			}
			else
			{
				std::cerr << result.error();
			}
#endif

			vk::InstanceCreateInfo createInfo({}, &appInfo, ValidationsLayers, extensions);

			this->setInstance(context, createInfo);
		}
		catch (const vk::SystemError& e)
		{
			std::cerr << "Failed to create Vulkan instance: " << e.what() << "\n";
			throw;
		}
	}

#ifndef NDEBUG
	void EngineCore::createDebugMessenger()
	{
		vk::DebugUtilsMessengerCreateInfoEXT debugCreateInfo;
		debugCreateInfo.messageSeverity =
			vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
			vk::DebugUtilsMessageSeverityFlagBitsEXT::eError |
			vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose |
			vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo;
		debugCreateInfo.messageType =
			vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
			vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
			vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance;
		debugCreateInfo.pfnUserCallback = this->debugCallback;
		debugCreateInfo.pUserData = this;

		this->setDebugMessenger(debugCreateInfo);
	}
#endif

	void EngineCore::createSurface(const vk::raii::Instance& instance, GLFWwindow* window)
	{
		VkInstance rawInstance = static_cast<VkInstance>(*instance);
		VkSurfaceKHR rawSurface;

		VkResult result = glfwCreateWindowSurface(
			rawInstance,
			window,
			nullptr,
			&rawSurface
		);

		if (result != VK_SUCCESS)
			throw std::runtime_error("Failed to create window surface");

		this->setSurface(static_cast<vk::SurfaceKHR>(rawSurface));
	}

	void EngineCore::pickPhysicalDevice(
		const vk::raii::Instance& instance, 
		const vk::raii::SurfaceKHR& surface)
	{
		using namespace GameEngine::Vulkan::PhysicalDevice;

		PhysicalDeviceValidator validator;
		auto result = validator.pickPhysicalDevice(*instance, *surface);
		this->setPhysicalDevice(result.first);
		this->setPhysicalDeviceCapabilities(result.second);
	}

	void EngineCore::createDevice(
		const vk::raii::PhysicalDevice& physicalDevice,
		const vk::raii::SurfaceKHR& surface,
		const PhysicalDeviceCapabilities& capabilities)
	{
		using namespace GameEngine::Vulkan::Device;

		DeviceCreator deviceCreator(*physicalDevice, capabilities);

		this->setDevice(deviceCreator.createDevice(*physicalDevice, *surface, capabilities));
		this->setGraphicsQueue(deviceCreator.getGraphicsQueueIndices(), 0);
		this->setPresentQueue(deviceCreator.getPresentQueueIndices(), 0);
	}

	void EngineCore::createSwapchain(
		const vk::raii::PhysicalDevice& physicalDevice,
		const vk::raii::Device& device,
		const vk::raii::SurfaceKHR& surface,
		GLFWwindow* window)
	{
		using namespace GameEngine::Vulkan::Swapchain;

		SwapchainCreator swapchainCreator;

		this->setSwapchain(swapchainCreator.createSwapchain(
			*physicalDevice, *device, *surface, window));
	}

	void EngineCore::initVulkan()
	{
		this->createInstance(getContext());

#ifndef NDEBUG
		this->createDebugMessenger();
#endif

		this->createSurface(getInstance(), getGLFWwindow());

		this->pickPhysicalDevice(getInstance(), getSurface());

		this->createDevice(getPhysicalDevice(), getSurface(), getPhysicalDeviceCapabilities());

		this->createSwapchain(
			getPhysicalDevice(), getDevice(), getSurface(), getGLFWwindow());
	}
	void EngineCore::mainLoop()
	{
		while (!glfwWindowShouldClose(getGLFWwindow()))
		{
			glfwPollEvents();
		}
	}

	void EngineCore::run()
	{
		initGLFWwindow();
		initVulkan();
		mainLoop();
	}
}