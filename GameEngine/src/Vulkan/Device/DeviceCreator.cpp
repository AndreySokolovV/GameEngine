#pragma once

#include "DeviceCreator.h"

namespace GameEngine::Vulkan::Device
{

	void DeviceCreator::initExtensions(
		const PhysicalDeviceCapabilities& capabilities,
		const std::vector<const char*>& desiredDeviceExtensions)
	{

		std::vector<const char*> enabledExtensions{};

		enabledExtensions.reserve(desiredDeviceExtensions.size());

		std::ranges::for_each(desiredDeviceExtensions,
			[&](const char* extension)
			{
				if (auxiliaryFunc::hasExtension(capabilities.extensions, extension))
				{
					enabledExtensions.push_back(extension);
				}
			});

		this->setEnabledExtensions(enabledExtensions);
	}

	void DeviceCreator::initFeatures(
		const vk::PhysicalDevice physicalDevice,
		const PhysicalDeviceCapabilities& capabilities)
	{
		featureChain enabledFeatures;
		featureChain supportedFeatures;

		bool supports11 = vk::apiVersionMinor(capabilities.apiVersion) >= 1;
		bool supports12 = vk::apiVersionMinor(capabilities.apiVersion) >= 2;
		bool supports13 = vk::apiVersionMinor(capabilities.apiVersion) >= 3;
		bool supports14 = vk::apiVersionMinor(capabilities.apiVersion) >= 4;

		bool supportsShaderObject = auxiliaryFunc::hasExtension(capabilities.extensions, vk::EXTShaderObjectExtensionName);
		bool supportsDynamicRenderingUnusedAttachments = auxiliaryFunc::hasExtension(capabilities.extensions,
			vk::EXTDynamicRenderingUnusedAttachmentsExtensionName);
		bool supportsRobustness2 = auxiliaryFunc::hasExtension(capabilities.extensions, vk::EXTRobustness2ExtensionName);

		if (!supports11)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceVulkan11Features>();
			supportedFeatures.unlink<vk::PhysicalDeviceVulkan11Features>();
		}
		if (!supports12)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceVulkan12Features>();
			supportedFeatures.unlink<vk::PhysicalDeviceVulkan12Features>();
		}
		if (!supports13)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceVulkan13Features>();
			supportedFeatures.unlink<vk::PhysicalDeviceVulkan13Features>();
		}
		if (!supports14)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceVulkan14Features>();
			supportedFeatures.unlink<vk::PhysicalDeviceVulkan14Features>();
		}
		if (!supportsRobustness2)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceRobustness2FeaturesEXT>();
			supportedFeatures.unlink<vk::PhysicalDeviceRobustness2FeaturesEXT>();
		}
		if (!supportsShaderObject)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceShaderObjectFeaturesEXT>();
			supportedFeatures.unlink<vk::PhysicalDeviceShaderObjectFeaturesEXT>();
		}
		if (!supportsDynamicRenderingUnusedAttachments)
		{
			enabledFeatures.unlink<vk::PhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT>();
			supportedFeatures.unlink<vk::PhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT>();
		}

		physicalDevice.getFeatures2(&supportedFeatures.get<vk::PhysicalDeviceFeatures2>());

		// --- Vulkan 1.0 Features ---

		auto& desiredCore = enabledFeatures.get<vk::PhysicalDeviceFeatures2>().features;
		const auto& supportedCore = supportedFeatures.get<vk::PhysicalDeviceFeatures2>().features;

		desiredCore.samplerAnisotropy = supportedCore.samplerAnisotropy;
		desiredCore.sampleRateShading = supportedCore.sampleRateShading;
		desiredCore.depthBounds = supportedCore.depthBounds;
		desiredCore.depthClamp = supportedCore.depthClamp;
		desiredCore.fillModeNonSolid = supportedCore.fillModeNonSolid;
		desiredCore.wideLines = supportedCore.wideLines;
		desiredCore.robustBufferAccess = supportedCore.robustBufferAccess;

		// --- Vulkan 1.1 Features ---
		if (supports11)
		{
			auto& desired11 = enabledFeatures.get<vk::PhysicalDeviceVulkan11Features>();
			const auto& supported11 = supportedFeatures.get<vk::PhysicalDeviceVulkan11Features>();
			desired11.shaderDrawParameters = supported11.shaderDrawParameters;
		}

		// --- Vulkan 1.2 Features ---
		if (supports12)
		{
			auto& desired12 = enabledFeatures.get<vk::PhysicalDeviceVulkan12Features>();
			const auto& supported12 = supportedFeatures.get<vk::PhysicalDeviceVulkan12Features>();

			desired12.timelineSemaphore = supported12.timelineSemaphore;
			desired12.bufferDeviceAddress = supported12.bufferDeviceAddress;
			desired12.descriptorIndexing = supported12.descriptorIndexing;
			desired12.scalarBlockLayout = supported12.scalarBlockLayout;
			desired12.bufferDeviceAddressCaptureReplay = supported12.bufferDeviceAddressCaptureReplay;
			desired12.shaderFloat16 = supported12.shaderFloat16;
			desired12.shaderInt8 = supported12.shaderInt8;
		}

		// --- Vulkan 1.3 Features ---

		if (supports13)
		{
			auto& desired13 = enabledFeatures.get<vk::PhysicalDeviceVulkan13Features>();
			const auto& supported13 = supportedFeatures.get<vk::PhysicalDeviceVulkan13Features>();

			desired13.dynamicRendering = supported13.dynamicRendering;
			desired13.synchronization2 = supported13.synchronization2;
			desired13.maintenance4 = supported13.maintenance4;
			desired13.shaderZeroInitializeWorkgroupMemory = supported13.shaderZeroInitializeWorkgroupMemory;
		}

		// --- Vulkan 1.4 Features ---

		if (supports14)
		{
			auto& desired14 = enabledFeatures.get<vk::PhysicalDeviceVulkan14Features>();
			const auto& supported14 = supportedFeatures.get<vk::PhysicalDeviceVulkan14Features>();

			desired14.pushDescriptor = supported14.pushDescriptor;
			desired14.hostImageCopy = supported14.hostImageCopy;
			desired14.pipelineRobustness = supported14.pipelineRobustness;
			desired14.dynamicRenderingLocalRead = supported14.dynamicRenderingLocalRead;
		}

		// --- Extension Features ---

		if (supportsRobustness2)
		{
			auto& desiredRobustness2 = enabledFeatures.get<vk::PhysicalDeviceRobustness2FeaturesEXT>();
			const auto& supportsRobustness2 = supportedFeatures.get<vk::PhysicalDeviceRobustness2FeaturesEXT>();

			desiredRobustness2.robustBufferAccess2 = supportsRobustness2.robustBufferAccess2;
		}
		if (supportsShaderObject)
		{
			auto& desiredhaderObject = enabledFeatures.get<vk::PhysicalDeviceShaderObjectFeaturesEXT>();
			const auto& supportedShaderObject = supportedFeatures.get<vk::PhysicalDeviceShaderObjectFeaturesEXT>();

			desiredhaderObject.shaderObject = supportedShaderObject.shaderObject;
		}
		if (supportsDynamicRenderingUnusedAttachments)
		{
			auto& desiredDynamicRenderingUnusedAttachments = enabledFeatures.
				get<vk::PhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT>();
			const auto& supportedDynamicRenderingUnusedAttachments = supportedFeatures.
				get<vk::PhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT>();

			desiredDynamicRenderingUnusedAttachments.dynamicRenderingUnusedAttachments =
				supportedDynamicRenderingUnusedAttachments.dynamicRenderingUnusedAttachments;
		}

		this->setEnabledFeatures(enabledFeatures);
	}


	vk::Device DeviceCreator::createDevice(
		const vk::PhysicalDevice physicalDevice,
		const vk::SurfaceKHR surface,
		const PhysicalDeviceCapabilities& capabilities)
	{

		std::pair<std::optional<uint32_t>, std::optional<uint32_t>> queueFamilyIndices;

		auto queueFimilies = physicalDevice.getQueueFamilyProperties();

		for (uint32_t i = 0; i < queueFimilies.size(); i++)
		{
			if (auxiliaryFunc::hasFlag(queueFimilies[i].queueFlags, vk::QueueFlagBits::eGraphics))
				queueFamilyIndices.first = i;


			vk::Bool32 presentSupport = physicalDevice.getSurfaceSupportKHR(i, surface);
			if (presentSupport)
			{
				queueFamilyIndices.second = i;
			}

			if (queueFamilyIndices.first.has_value() && queueFamilyIndices.second.has_value())
				break;
		}

		if (!queueFamilyIndices.first.has_value())
		{
			throw("Graphics queue family not found!");
		}
		if (!queueFamilyIndices.first.has_value())
		{
			throw("Present queue family not found!");
		}

		std::vector<vk::DeviceQueueCreateInfo> queueCreateInfos;

		std::set<uint32_t> uniqueQueueFilimies = { queueFamilyIndices.first.value(), queueFamilyIndices.second.value() };

		float queuePriority = 1.0f;

		std::ranges::for_each(uniqueQueueFilimies,
			[&](uint32_t queueFamily)
			{
				queueCreateInfos.emplace_back(vk::DeviceQueueCreateInfo(
					{},
					queueFamily,
					1,
					&queuePriority
				));
			});

		std::vector<const char*> deviceExtensions = this->getEnabledExtensions();

		featureChain deviceFeatures = this->getEnabledFeatures();

		vk::DeviceCreateInfo createInfo{};

		createInfo.setQueueCreateInfos(queueCreateInfos)
			.setPEnabledExtensionNames(deviceExtensions)
			.setPNext(&deviceFeatures.get<vk::PhysicalDeviceFeatures2>())
			.setPEnabledFeatures(nullptr);

		this->setGraphicsQueueIndices(queueFamilyIndices.first.value());
		this->setPresentQueueIndices(queueFamilyIndices.second.value());

		return physicalDevice.createDevice(createInfo);
	}
}