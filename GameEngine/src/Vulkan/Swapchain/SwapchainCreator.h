#pragma once

#include <BasicIncludes.h>
#include "AuxiliaryHeader.h"

#include <limits>
#include <cstdint>
#include <ranges>
#include <vector>
#include <algorithm>
#include <utility>

namespace GameEngine::Vulkan::Swapchain
{
	namespace auxiliaryFunc = GameEngine::Auxiliary::Functions;

	struct SurfaceFormatCandidate
	{
		vk::SurfaceFormatKHR format = {};
		uint16_t score = 0;

		SurfaceFormatCandidate(
			const vk::SurfaceFormatKHR& format,
			uint16_t score
		)
			: format(format),
			score(score)
		{
		}
	};

	struct SwapchainDetails
	{
		vk::SurfaceCapabilitiesKHR capabilities = {};
		std::vector<vk::SurfaceFormatKHR> formats = {};
		std::vector<vk::PresentModeKHR> presentModes = {};

		SwapchainDetails(
			vk::SurfaceCapabilitiesKHR capabilities,
			std::vector<vk::SurfaceFormatKHR> formats,
			std::vector<vk::PresentModeKHR> presentModes)
			: capabilities(std::move(capabilities)),
			formats(std::move(formats)),
			presentModes(std::move(presentModes))
		{
		}
		SwapchainDetails() : capabilities{}, formats{}, presentModes{}
		{
		}

	};

	class SwapchainCreator
	{
	public:

		vk::SwapchainKHR createSwapchain(
			vk::PhysicalDevice physicalDevice,
			vk::Device device,
			vk::SurfaceKHR surface,
			GLFWwindow* window,
			vk::SwapchainKHR oldSwapchain = nullptr);

	private:

		static SwapchainDetails querySwapchainDetails(
			const vk::PhysicalDevice physicalDevice,
			const vk::SurfaceKHR surface);

		static uint16_t rateSurfaceFormat(const vk::SurfaceFormatKHR& format);

		static vk::SurfaceFormatKHR chooseSurfaceFormat(
			const std::vector<vk::SurfaceFormatKHR>& availableFormats);

		static vk::PresentModeKHR choosePresentMode(
			const std::vector<vk::PresentModeKHR>& availablePresetModes);

		static vk::Extent2D chooseExtent(
			const vk::SurfaceCapabilitiesKHR& capabilities,
			GLFWwindow* window);

		static vk::CompositeAlphaFlagBitsKHR chooseCompositAlpha(
			vk::CompositeAlphaFlagsKHR avaliableAlphaFlags);

		static uint32_t chooseImageCount(
			const vk::SurfaceCapabilitiesKHR& capabilities);
	};
}