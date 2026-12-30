#pragma once

#include "BasicIncludes.h"
#include "AuxiliaryHeader.h"

#include <vector>
#include <unordered_set>
#include <expected>
#include <algorithm>
#include <ranges>
#include <string>
#include <string_view>
#include <concepts>
#include <format>
#include <set>

namespace GameEngine::Vulkan::Device
{
	namespace auxiliaryFunc = GameEngine::Auxiliary::Functions;

	using featureChain = vk::StructureChain<
		vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceVulkan12Features,
		vk::PhysicalDeviceVulkan13Features,
		vk::PhysicalDeviceVulkan14Features,
		vk::PhysicalDeviceRobustness2FeaturesEXT,
		vk::PhysicalDeviceShaderObjectFeaturesEXT,
		vk::PhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT
	>;

	class DeviceCreator
	{
	public:

		DeviceCreator(
			vk::PhysicalDevice physicalDevice,
			const PhysicalDeviceCapabilities& capabilities);

		vk::Device createDevice(
			vk::PhysicalDevice physicalDevice,
			vk::SurfaceKHR surface,
			const PhysicalDeviceCapabilities& capabilities);

		uint32_t getGraphicsQueueIndices() const { return this->graphicsQueueIndices; }
		uint32_t getPresentQueueIndices() const { return this->presentQueueIndices; }

		const std::vector<const char*>& getDesiredExtensions() const
		{
			return this->desiredExtensions;
		}

		const std::vector<const char*>& getEnabledExtensions() const
		{
			return this->enabledExtensions;
		}

		const featureChain& getEnabledFeatures() const
		{
			return this->enabledFeatures;
		}

	private:

		std::vector<const char*> desiredExtensions{};
		std::vector<const char*> enabledExtensions{};
		uint32_t graphicsQueueIndices{};
		uint32_t presentQueueIndices{};

		featureChain enabledFeatures;

	private:

		void setEnabledExtensions(const std::vector<const char*>& extensions)
		{
			this->enabledExtensions = extensions;
		}

		void setEnabledFeatures(const featureChain& features)
		{
			this->enabledFeatures = features;
		}

		void setGraphicsQueueIndices(const uint32_t familyIndex)
		{
			this->graphicsQueueIndices = familyIndex;
		}

		void setPresentQueueIndices(const uint32_t familyIndex)
		{
			this->presentQueueIndices = familyIndex;
		}

		void initExtensions(
			const PhysicalDeviceCapabilities& capabilities,
			const std::vector<const char*>& desiredDeviceExtensions);
		void initFeatures(
			vk::PhysicalDevice physicalDevice,
			const PhysicalDeviceCapabilities& capabilities);

	};

	inline DeviceCreator::DeviceCreator(
		vk::PhysicalDevice physicalDevice,
		const PhysicalDeviceCapabilities& capabilities)
	{
		this->desiredExtensions = {
			vk::EXTRobustness2ExtensionName,
			vk::EXTShaderObjectExtensionName,
			vk::EXTDynamicRenderingUnusedAttachmentsExtensionName,

			vk::KHRSwapchainExtensionName,
			vk::KHRSynchronization2ExtensionName,
			vk::KHRDynamicRenderingExtensionName,
			vk::KHRBufferDeviceAddressExtensionName,
			vk::EXTDescriptorIndexingExtensionName
		};

		this->initExtensions(capabilities, getDesiredExtensions());
		this->initFeatures(physicalDevice, capabilities);
	}
}