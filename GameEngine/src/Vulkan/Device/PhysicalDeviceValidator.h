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
#include <cstdint>

namespace GameEngine::Vulkan::PhysicalDevice
{
    namespace auxiliaryFunc = GameEngine::Auxiliary::Functions;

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

		Result()
			: errors{},
			warnings{}
		{
		}
	};

	struct PhysicalDeviceCandidate
	{
		vk::PhysicalDevice physicalDevice;
		Result result;
		uint16_t score;
		PhysicalDeviceCapabilities capabilities;

		PhysicalDeviceCandidate(
			vk::PhysicalDevice physicalDevice,
			Result result,
			int score,
			PhysicalDeviceCapabilities capabilities)
			: physicalDevice(physicalDevice),
			result{ std::move(result) },
			score(score),
			capabilities(std::move(capabilities))
		{
		}
		PhysicalDeviceCandidate(
			vk::PhysicalDevice physicalDevice,
			Result result)
			: physicalDevice(physicalDevice),
			result{ std::move(result) }
		{
		}
	};


    class PhysicalDeviceValidator
    {

    public:

        std::pair<vk::PhysicalDevice, PhysicalDeviceCapabilities> pickPhysicalDevice(
            vk::Instance instance, vk::SurfaceKHR surface);

    private:

        template<typename T>
            requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
        static void appendErrors(Result* mainResult, T&& errors);

        template<typename T>
            requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
        static void appendWarnings(Result* mainResult, T&& warnings);

        static Result hasGraphicsQueue(vk::PhysicalDevice physicalDevice);
        static Result hasPresentationSupport(
            vk::PhysicalDevice physicalDevice,
            vk::SurfaceKHR surface);
        static Result hasSwapchainSupport(vk::PhysicalDevice physicalDevice);
        static Result hasRequiredFormats(
            vk::PhysicalDevice physicalDevice,
            vk::SurfaceKHR);
        static Result hasRequiredMemoryTypes(vk::PhysicalDevice physicalDevice);
        static Result meetsMinLimits(vk::PhysicalDevice physicalDevice);
        static Result hasRequirementFeatures(vk::PhysicalDevice physicalDevice);

        Result checkPhysicalDeviceMinRequirements(
            vk::PhysicalDevice physicalDevice,
            vk::SurfaceKHR surface);

        static uint16_t rateDeviceType(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);
        static uint16_t rateMemorySize(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);
        static uint16_t rateModernFeatures(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);
        static uint16_t rateExtension(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);
        static uint16_t rateLimits(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);
        static uint16_t rateApiVersion(
            vk::PhysicalDevice physicalDevice,
            PhysicalDeviceCapabilities* capabilities);

        std::pair<uint16_t, PhysicalDeviceCapabilities> ratePhysicalDevice(const vk::PhysicalDevice physicalDevice);
    };
}