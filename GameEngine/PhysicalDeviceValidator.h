#pragma once

#include "BasicIncludes.h"
#include <vector>
#include <unordered_set>
#include <expected>
#include <algorithm>
#include <ranges>
#include <string>
#include <string_view>
#include <concepts>
#include <format>

struct Result
{
    std::vector<std::string> errors{};
    std::vector<std::string> warnings{};

    bool ok() const { return errors.empty(); }
    bool hasWarnings() const { return !warnings.empty(); }

    template<typename E, typename W>
    requires std::constructible_from<std::vector<std::string>, E> ||
    std::constructible_from<std::string, E> ||
    std::constructible_from<std::vector<std::string>, W> ||
    std::constructible_from<std::string, W>
    Result(E&& error, W&& warning)
    {
        if constexpr (std::constructible_from<std::vector<std::string>, E>)
            this->errors.insert(errors.end(), error.begin(), error.end());

        else if constexpr (std::constructible_from<std::string, E>)
            this->errors.emplace_back(std::forward<E>(error));
        
        if constexpr (std::constructible_from<std::vector<std::string>, W>)
            this->warnings.insert(warnings.end(), warning.begin(), warning.end());

        else if constexpr (std::constructible_from<std::string, W>)
            this->warnings.emplace_back(std::forward<W>(warning));
    }

    template<typename E>
    requires std::constructible_from<std::vector<std::string>, E> ||
    std::constructible_from<std::string, E>
    Result(E&& error)
    {
        if constexpr (std::constructible_from<std::vector<std::string>, E>)
            this->errors.insert(errors.end(), error.begin(), error.end());
        if constexpr (std::constructible_from<std::string, E>)
            this->errors.emplace_back(std::forward<E>(error));
    }

    Result() : errors{}, warnings{}
    {
    }
};

struct ExtensionPropertiesHash
{
    std::size_t operator()(const vk::ExtensionProperties& extension) const
    {
        auto nameHashed = std::hash<std::string_view>{}(extension.extensionName);
        auto versionHashed = std::hash<uint32_t>{}(extension.specVersion);

        return nameHashed ^ (versionHashed + 0x9e3779b9 + (nameHashed << 6) + (nameHashed >> 2));
    }
};

struct physicalDeviceCapabilities
{
    vk::PhysicalDeviceType DeviceType{};
    uint64_t vram = 0;
    vk::PhysicalDeviceFeatures features{};
    std::unordered_set<vk::ExtensionProperties, ExtensionPropertiesHash> extensions{};
    vk::PhysicalDeviceLimits limits{};
    uint32_t driverVersion{};
    uint32_t apiVersion{};
};

struct PhysicalDeviceCandidate
{
    vk::PhysicalDevice physicalDevice;
    std::vector<std::string> warnings;
    int score;
    physicalDeviceCapabilities capabilities;


    PhysicalDeviceCandidate(const vk::PhysicalDevice physicalDevice, const std::vector<std::string>& warnings, 
        const int score, const physicalDeviceCapabilities capabilities)
        : physicalDevice(std::move(physicalDevice)), score(std::move(score)), 
        warnings{std::move(warnings)}, capabilities(std::move(capabilities))
    {
    }

};

class PhysicalDeviceValidator
{

public:

    std::pair<vk::PhysicalDevice, physicalDeviceCapabilities> pickPhysicalDevice(
        const vk::Instance& instance, const vk::SurfaceKHR& surface);

private:

    template<typename T>
        requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
    void appendErrors(Result* mainResult, T&& errors);

    template<typename T>
        requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
    void appendWarnings(Result* mainResult, T&& warnings);

    Result hasGraphicsQueue(const vk::PhysicalDevice& physicalDevice);
    Result hasPresentationSupport(
        const vk::PhysicalDevice& physicalDevice,
        const vk::SurfaceKHR& surface);
    Result hasSwapchainSupport(const vk::PhysicalDevice& physicalDevice);
    Result hasRequiredFormats(const vk::PhysicalDevice& physicalDevice);
    Result hasRequiredMemoryTypes(const vk::PhysicalDevice& physicalDevice);
    Result meetsMinLimits(const vk::PhysicalDevice& physicalDevice);
    Result hasRequirementFeatures(const vk::PhysicalDevice& physicalDevice);
    Result checkPhysicalDeviceMinRequirements(
        const vk::PhysicalDevice& physicalDevice, const vk::SurfaceKHR& surface);

    int rateDeviceType(const vk::PhysicalDevice& physicalDevice,
        physicalDeviceCapabilities* capabilities);
    int rateMemorySize(const vk::PhysicalDevice& physicalDevice,
        physicalDeviceCapabilities* capabilities);
    int rateModernFeatures(const vk::PhysicalDevice& physicalDevice,
        physicalDeviceCapabilities* capabilities);
    int rateExtension(const vk::PhysicalDevice& physicalDevice,
        physicalDeviceCapabilities* capabilities);
    int rateLimits(const vk::PhysicalDevice& physicaDevice,
        physicalDeviceCapabilities* capabilities);
    int rateApiVersion(const vk::PhysicalDevice& physicalDevice,
        physicalDeviceCapabilities* capabilities);
    std::pair<int, physicalDeviceCapabilities> ratePhysicalDevice(const vk::PhysicalDevice& physicalDevice);
};