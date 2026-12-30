#pragma once

#include <SwapchainCreator.h>

namespace GameEngine::Vulkan::Swapchain
{
	SwapchainDetails SwapchainCreator::querySwapchainDetails(
		const vk::PhysicalDevice physicalDevice,
		const vk::SurfaceKHR surface)
	{
		return SwapchainDetails{
			std::move(physicalDevice.getSurfaceCapabilitiesKHR(surface)),
			std::move(physicalDevice.getSurfaceFormatsKHR(surface)),
			std::move(physicalDevice.getSurfacePresentModesKHR(surface))
		};
	}

	uint16_t SwapchainCreator::rateSurfaceFormat(const vk::SurfaceFormatKHR& format)
	{
		uint16_t score = 0;

		switch (format.format)
		{
		case vk::Format::eR16G16B16A16Sfloat:
			score += 120;
			break;

		case vk::Format::eA2B10G10R10UnormPack32:
			score += 110;
			break;

		case vk::Format::eR8G8B8A8Srgb:
			score += 100;
			break;

		case vk::Format::eB8G8R8A8Unorm:
		case vk::Format::eR8G8B8A8Unorm:
			score += 80;
			break;

		default:
			score += 20;
			break;
		}

		switch (format.colorSpace)
		{
		case vk::ColorSpaceKHR::eHdr10St2084EXT:
		case vk::ColorSpaceKHR::eHdr10HlgEXT:
			score += 120;
			break;

		case vk::ColorSpaceKHR::eExtendedSrgbLinearEXT:
		case vk::ColorSpaceKHR::eDisplayP3LinearEXT:
			score += 80;
			break;

		default:
			score += 20;
			break;
		}

		return score;
	}

	vk::SurfaceFormatKHR SwapchainCreator::chooseSurfaceFormat(
		const std::vector<vk::SurfaceFormatKHR>& availableFormats)
	{
		const auto idealFormatIterator = std::ranges::find_if(
			availableFormats,
			[](const auto& format)
			{
				return format.format == vk::Format::eB8G8R8A8Srgb &&
					format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear;
			});

		if (idealFormatIterator != availableFormats.end())
			return *idealFormatIterator;


		const auto bestFormatIterator = std::ranges::max_element(availableFormats, {}, &SwapchainCreator::rateSurfaceFormat);
		return *bestFormatIterator;
	}

	vk::PresentModeKHR SwapchainCreator::choosePresentMode(
		const std::vector<vk::PresentModeKHR>& availablePresetModes
	)
	{
		if(std::ranges::any_of(availablePresetModes,
			[](const vk::PresentModeKHR value) 
			{ 
				return vk::PresentModeKHR::eMailbox == value; 
			}))
			return vk::PresentModeKHR::eMailbox;

		return vk::PresentModeKHR::eFifo;
	}

	vk::Extent2D SwapchainCreator::chooseExtent(
		const vk::SurfaceCapabilitiesKHR& capabilities,
		GLFWwindow* window
	)
	{
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return capabilities.currentExtent;
		}

		int width = 0, height = 0;
		glfwGetFramebufferSize(window, &width, &height);

		while (width == 0 || height == 0)
		{
			glfwGetFramebufferSize(window, &width, &height);
			glfwWaitEvents();
		}

		uint32_t uWidth = static_cast<uint32_t>(width);
		uint32_t uHeight = static_cast<uint32_t>(height);

		return {
			std::clamp<uint32_t>(
				uWidth,
				capabilities.minImageExtent.width,
				capabilities.maxImageExtent.width),
			std::clamp<uint32_t>(
				uHeight,
				capabilities.minImageExtent.height,
				capabilities.maxImageExtent.height)
		};
	}

	uint32_t SwapchainCreator::chooseImageCount(
		const vk::SurfaceCapabilitiesKHR& capabilities)
	{
		uint32_t desiredImageCount = 3;

		if (capabilities.maxImageCount > 0)
		{
			desiredImageCount = std::min(desiredImageCount, capabilities.maxImageCount);
		}

		return std::max(desiredImageCount, capabilities.minImageCount);
	}

	vk::CompositeAlphaFlagBitsKHR SwapchainCreator::chooseCompositAlpha(
		vk::CompositeAlphaFlagsKHR avaliableAlphaFlags)
	{
		if (auxiliaryFunc::hasFlag(avaliableAlphaFlags, vk::CompositeAlphaFlagBitsKHR::eOpaque))
			return vk::CompositeAlphaFlagBitsKHR::eOpaque;
		if (auxiliaryFunc::hasFlag(avaliableAlphaFlags, vk::CompositeAlphaFlagBitsKHR::ePreMultiplied))
			return vk::CompositeAlphaFlagBitsKHR::ePreMultiplied;
		if (auxiliaryFunc::hasFlag(avaliableAlphaFlags, vk::CompositeAlphaFlagBitsKHR::ePostMultiplied))
			return vk::CompositeAlphaFlagBitsKHR::ePostMultiplied;

		return vk::CompositeAlphaFlagBitsKHR::eInherit;
	}

	vk::SwapchainKHR SwapchainCreator::createSwapchain(
		const vk::PhysicalDevice physicalDevice,
		const vk::Device device,
		const vk::SurfaceKHR surface,
		GLFWwindow* window,
		const vk::SwapchainKHR oldSwapchain)
	{
		const SwapchainDetails swapchainDetails = SwapchainCreator::querySwapchainDetails(physicalDevice, surface);

		vk::SurfaceFormatKHR surfaceFormat = SwapchainCreator::chooseSurfaceFormat(swapchainDetails.formats);
		vk::PresentModeKHR presentMode = SwapchainCreator::choosePresentMode(swapchainDetails.presentModes);
		vk::Extent2D extent = SwapchainCreator::chooseExtent(swapchainDetails.capabilities, window);
		vk::CompositeAlphaFlagBitsKHR compositeAlpha = 
			SwapchainCreator::chooseCompositAlpha(swapchainDetails.capabilities.supportedCompositeAlpha);

		uint32_t minImageCount = chooseImageCount(swapchainDetails.capabilities);

		vk::SwapchainCreateInfoKHR createInfo{};

		createInfo.setSurface(surface)
			.setMinImageCount(minImageCount)
			.setImageFormat(surfaceFormat.format)
			.setImageColorSpace(surfaceFormat.colorSpace)
			.setImageExtent(extent)
			.setImageArrayLayers(1)
			.setImageUsage(vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc)
			.setImageSharingMode(vk::SharingMode::eExclusive)
			.setPreTransform(swapchainDetails.capabilities.currentTransform)
			.setCompositeAlpha(compositeAlpha)
			.setPresentMode(presentMode)
			.setClipped(true)
			.setOldSwapchain(oldSwapchain);
		return device.createSwapchainKHR(createInfo);
	}
}