#pragma once

#include "EngineCore.h"
#include "PhysicalDeviceValidator.h"
#include "AuxiliaryFunc.h"


void EngineCore::initGLFWwindow()
{

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	GLFWwindow* rawWindow = glfwCreateWindow(this->getWindowWidth(), this->getWindowHeight(), "GameEngine", nullptr, nullptr);

	if (!rawWindow)
	{
		throw std::runtime_error("Failed to create GLFW window");
	}

	this->setGLFWwindow(rawWindow);
}

VKAPI_ATTR vk::Bool32 VKAPI_CALL EngineCore::debugCallback(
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

void EngineCore::createVulkanInstance()
{
	try
	{
		
		uint32_t apiVersion = getContext().enumerateInstanceVersion();
		apiVersion = std::max(apiVersion, VK_API_VERSION_1_3);

		vk::ApplicationInfo appInfo(
			"GameEngine",
			VK_MAKE_VERSION(1, 0, 0),
			"Engine",
			VK_MAKE_VERSION(1, 0, 0),
			apiVersion
		);

		std::vector<const char*> extensions = auxiliaryFunc::getRequiredExtensions();

		std::vector<const char*> ValidationsLayers;
		
#ifndef NDEBUG
		if (auto result = auxiliaryFunc::checkValidationLayerSupport(getContext()); result.has_value())
		{
			ValidationsLayers.emplace_back("VK_LAYER_KHRONOS_validation");
		}
		else
		{
			std::cerr << result.error();
		}
#endif

		vk::InstanceCreateInfo createInfo({}, &appInfo, ValidationsLayers, extensions);

		this->setVulkanInstance(getContext(), createInfo);
	}
	catch(const vk::SystemError& e)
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

void EngineCore::createVulkanSurface()
{ 
	VkInstance rawInstance = static_cast<VkInstance>(this->getVulkanInstance());
	VkSurfaceKHR rawSurface;
	
	VkResult result = glfwCreateWindowSurface(
		rawInstance,
		this->getGLFWwindow(),
		nullptr,
		&rawSurface
	);

	if (result != VK_SUCCESS)
		throw std::runtime_error("Failed to create window surface");
	
	this->setSurface(static_cast<vk::SurfaceKHR>(rawSurface));
}

void EngineCore::pickPhysicalDevice()
{
	PhysicalDeviceValidator validator;
	auto result = validator.pickPhysicalDevice(getVulkanInstance(), getSurface());
	this->setPhysicalDevice(result.first);
	this->setPhysicalDeviceCapabilities(result.second);
}

void EngineCore::createLogicalDevice()
{

}

void EngineCore::initVulkan()
{
	createVulkanInstance();

#ifndef NDEBUG
	createDebugMessenger();
#endif
	createVulkanSurface();

	pickPhysicalDevice();

	createLogicalDevice();

}
void EngineCore::mainLoop()
{
	while (!glfwWindowShouldClose(window.get()))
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