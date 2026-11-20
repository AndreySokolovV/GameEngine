#pragma once

#include "BasicIncludes.h"

namespace auxiliaryFunc
{
	template<typename Flags, typename FlagBit>
	constexpr bool hasFlag(Flags flags, FlagBit flagbit)
	{
		return (flags & flagbit) == flagbit;
	}


	std::vector<const char*> getRequiredExtensions()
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
	std::expected<void, std::string> checkValidationLayerSupport(const vk::raii::Context& context)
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

}