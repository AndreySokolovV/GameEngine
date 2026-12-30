#pragma once

#include "BasicIncludes.h"
#include "vector"
#include "string_view"
#include "expected"
#include "unordered_set"

namespace GameEngine
{
    struct ExtensionPropertiesHash
    {
        using is_transparent = void;

        std::size_t operator()(const vk::ExtensionProperties& extension) const noexcept
        {
            return std::hash<std::string_view>{}(extension.extensionName);
        }
        std::size_t operator()(const std::string_view& extensionName) const noexcept
        {
            return std::hash<std::string_view>{}(extensionName);
        }
    };

    struct ExtensionPropertiesCompare
    {
        using is_transparent = void;

        bool operator()(
            const vk::ExtensionProperties& leftExtension,
            const vk::ExtensionProperties& rightExtension) const noexcept
        {
            return std::string_view(leftExtension.extensionName) == std::string_view(rightExtension.extensionName);
        }
        bool operator()(
            const std::string_view& extensionName,
            const vk::ExtensionProperties& rightExtension) const noexcept
        {
            return extensionName == std::string_view(rightExtension.extensionName);
        }
        bool operator()(
            const vk::ExtensionProperties& leftExtension,
            const std::string_view& extensionName) const noexcept
        {
            return std::string_view(leftExtension.extensionName) == extensionName;
        }
    };

    using ExtensionSet = std::unordered_set<vk::ExtensionProperties, ExtensionPropertiesHash, ExtensionPropertiesCompare>;

    struct PhysicalDeviceCapabilities
    {
        vk::PhysicalDeviceType DeviceType{};
        uint64_t vram = 0;
        vk::PhysicalDeviceFeatures2 features2{};
        ExtensionSet extensions{};
        vk::PhysicalDeviceLimits limits{};
        uint32_t driverVersion{};
        uint32_t apiVersion{};
    };
}

namespace GameEngine::Auxiliary::Functions
{
	template<typename Flags, typename FlagBit>
	inline constexpr bool hasFlag(Flags& flags, FlagBit flagbit)
	{
		return (flags & flagbit) == flagbit;
	}
	
	inline bool hasExtension(const ExtensionSet& extensions, const std::string_view& extensionName)
	{
		return extensions.find(extensionName) != extensions.end();
	}
}