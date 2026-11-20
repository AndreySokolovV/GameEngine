#pragma once

#include "PhysicalDeviceValidator.h"
#include "AuxiliaryFunc.h"

Result PhysicalDeviceValidator::hasGraphicsQueue(const vk::PhysicalDevice& physicalDevice)
{
	auto queueFamilies = physicalDevice.getQueueFamilyProperties();

	if (std::ranges::any_of(queueFamilies,
		[](const auto& queueFamily)
		{
			return auxiliaryFunc::hasFlag(queueFamily.queueFlags, vk::QueueFlagBits::eGraphics);
		}))
		return {};

		return { "GPU doesn't support graphics queue" };
}

Result PhysicalDeviceValidator::hasPresentationSupport(
	const vk::PhysicalDevice& physicalDevice,
	const vk::SurfaceKHR& surface)
{
	auto queueFamilies = physicalDevice.getQueueFamilyProperties();
	for (uint32_t i = 0; i < queueFamilies.size(); i++)
	{
		if (physicalDevice.getSurfaceSupportKHR(i, surface))
		{
			return {};
		}
	}

	return Result("GPU doesn't support presentation for the given surface");
}

Result PhysicalDeviceValidator::hasSwapchainSupport(const vk::PhysicalDevice& physicalDevice)
{
	auto extensions = physicalDevice.enumerateDeviceExtensionProperties();

	if (std::ranges::any_of(extensions | std::views::transform(
		[](const auto& extension)
		{
			return std::string_view(extension.extensionName);
		}),
		[](const std::string_view name)
		{
			return name == vk::KHRSwapchainExtensionName;
		}))
		return {};
	return { "GPU doesnt support swapchain" };
}

Result PhysicalDeviceValidator::hasRequiredFormats(const vk::PhysicalDevice& physicalDevice)
{
	constexpr std::array depthFormats = {
		vk::Format::eD32Sfloat,
		vk::Format::eD24UnormS8Uint,
		vk::Format::eD32SfloatS8Uint
	};

	if (std::ranges::any_of(depthFormats,
		[&physicalDevice](const auto& depthFormat)
		{
			auto depthFormatProperties = physicalDevice.getFormatProperties(depthFormat);
			return auxiliaryFunc::hasFlag(depthFormatProperties.optimalTilingFeatures,
				vk::FormatFeatureFlagBits::eDepthStencilAttachment);
		}))
		return {};
	return { "GPU doesnt support any of the required depth formats: eD32Sfloat / eD24UnormS8Uint / eD32SfloatS8Uint" };
}

Result PhysicalDeviceValidator::hasRequiredMemoryTypes(const vk::PhysicalDevice& physicalDevice)
{
	auto memoryProperties = physicalDevice.getMemoryProperties();

	bool hasDeviceLocal = false;
	bool hasHostVisibleAndCoherent = false;

	for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; i++)
	{
		auto flags = memoryProperties.memoryTypes[i].propertyFlags;
		if (auxiliaryFunc::hasFlag(flags, vk::MemoryPropertyFlagBits::eDeviceLocal))
		{
			hasDeviceLocal = true;
		}
		if (auxiliaryFunc::hasFlag(flags, vk::MemoryPropertyFlagBits::eHostVisible) &&
			auxiliaryFunc::hasFlag(flags, vk::MemoryPropertyFlagBits::eHostCoherent))
		{
			hasHostVisibleAndCoherent = true;
		}
	}

	if (hasDeviceLocal && hasHostVisibleAndCoherent) return {};
	return { "GPU doenst support required memory types: eDeviceLocal && eHostVisible && eHostCoherent" };
}

Result PhysicalDeviceValidator::meetsMinLimits(const vk::PhysicalDevice& physicalDevice)
{
	auto limits = physicalDevice.getProperties().limits;

	Result result;
	result.errors.reserve(8);
	
	auto hardCheck = [&result](uint32_t actual, uint32_t required, std::string_view name)
		{
			if (actual < required)
			{
				result.errors.emplace_back(
					std::format("{}: required: {}, GPU have: {}", name, required, actual));
			}
		};

	auto softCheck = [&](uint32_t actual, uint32_t recommended, std::string_view name) 
		{
			if (actual < recommended)
			{
				result.warnings.emplace_back(
					std::format("{}: recommended: {}, GPU have: {}", name, recommended, actual));
			}
		};

	hardCheck(limits.maxColorAttachments, 4, "Color attachments (MRT)");
	hardCheck(limits.maxVertexInputAttributes, 8, "Vertex input attributes");
	hardCheck(limits.maxBoundDescriptorSets, 4, "Bound descriptor sets");
	hardCheck(limits.maxPerStageDescriptorSamplers, 16, "Per-stage samplers");
	hardCheck(limits.maxPerStageDescriptorUniformBuffers, 16, "Per-stage UBOs");

	softCheck(limits.maxImageDimension2D, 4096, "2D image size");
	softCheck(limits.maxFramebufferWidth, 4096, "Framebuffer width");
	softCheck(limits.maxFramebufferHeight, 4096, "Framebuffer height");
	softCheck(limits.maxPushConstantsSize, 128, "Push constants");
	softCheck(limits.maxDescriptorSetSamplers, 96, "Samplers per set");
	softCheck(limits.maxDescriptorSetUniformBuffers, 96, "UBOs per set");
	softCheck(limits.maxDescriptorSetStorageBuffers, 24, "SSBOs per set");

	if (limits.maxSamplerAnisotropy < 16.0f) 
	{
		result.warnings.emplace_back(
			std::format("Anisotropy: recommended: 16x, GPU have: {:.0f}x",
				limits.maxSamplerAnisotropy));
	}

	if (!(limits.framebufferColorSampleCounts & vk::SampleCountFlagBits::e4)) 
	{
		result.warnings.emplace_back("4x MSAA not supported");
	}

	return std::move(result);
}

Result PhysicalDeviceValidator::hasRequirementFeatures(const vk::PhysicalDevice& physicalDevice)
{
	auto features = physicalDevice.getFeatures();

	Result result;
	result.errors.reserve(2);

	if (!features.samplerAnisotropy)
		result.errors.emplace_back("Anisotropic filtering doens't support");
	if (!features.textureCompressionBC)
		result.errors.emplace_back("Block compression doesn't support");

	return std::move(result);
}

template<typename T> 
	requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
void PhysicalDeviceValidator::appendErrors(Result* mainResult, T&& errors)
{
	mainResult->errors.insert(mainResult->errors.begin(), errors.begin(), errors.end());
}

template<typename T>
	requires std::same_as<std::remove_cvref_t<T>, std::vector<std::string>>
void PhysicalDeviceValidator::appendWarnings(Result* mainResult, T&& warnings)
{
	mainResult->warnings.insert(mainResult->warnings.begin(), warnings.begin(), warnings.end());
}


Result PhysicalDeviceValidator::checkPhysicalDeviceMinRequirements(
	const vk::PhysicalDevice& physicalDevice, const vk::SurfaceKHR& surface)
{
	Result mainResult;
	mainResult.errors.reserve(16);
	auto checkTemplate = [&mainResult,this](auto&& result)
		{
			if (!result.ok())
			{
				this->appendErrors(&mainResult, result.errors);
			}
			if (result.hasWarnings())
			{
				this->appendWarnings(&mainResult, result.warnings);
			}
		};
	
 	checkTemplate(this->hasGraphicsQueue(physicalDevice));
	checkTemplate(this->hasPresentationSupport(physicalDevice, surface)); 
	checkTemplate(this->hasSwapchainSupport(physicalDevice));
	checkTemplate(this->hasRequiredFormats(physicalDevice));
	checkTemplate(this->hasRequiredMemoryTypes(physicalDevice));
	checkTemplate(this->meetsMinLimits(physicalDevice));
	checkTemplate(this->hasRequirementFeatures(physicalDevice));
	
	return std::move(mainResult);
}

int PhysicalDeviceValidator::rateDeviceType(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto deviceType = physicalDevice.getProperties().deviceType;
	capabilities->DeviceType = deviceType;

	switch (deviceType)
	{
	case vk::PhysicalDeviceType::eDiscreteGpu:
		return 1000;
	case vk::PhysicalDeviceType::eIntegratedGpu:
		return 500;
	case vk::PhysicalDeviceType::eVirtualGpu:
		return 300;
	case vk::PhysicalDeviceType::eCpu:
		return 100;
	default:
		return 0;
	}
}

int PhysicalDeviceValidator::rateMemorySize(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto memoryProperties = physicalDevice.getMemoryProperties();
	uint64_t vram = 0;
	std::ranges::for_each(memoryProperties.memoryHeaps,
		[&vram](const vk::MemoryHeap memoryHeap)
		{
			if (auxiliaryFunc::hasFlag(memoryHeap.flags, vk::MemoryHeapFlagBits::eDeviceLocal))
				vram += memoryHeap.size;
		});

	capabilities->vram = vram;
	return (50 * static_cast<int>(vram / (1024 * 1024 * 1024)));
}

int PhysicalDeviceValidator::rateModernFeatures(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto features = physicalDevice.getFeatures();
	int score = 0;

	if (features.fillModeNonSolid) score += 30;
	if (features.largePoints) score += 20;
	if (features.wideLines) score += 20;

	if (features.geometryShader) score += 50;
	if (features.tessellationShader) score += 50;
	if (features.multiDrawIndirect) score += 40;
	if (features.shaderStorageImageWriteWithoutFormat) score += 30;

	capabilities->features = std::move(features);
	return score;
}

int PhysicalDeviceValidator::rateExtension(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto extensions = physicalDevice.enumerateDeviceExtensionProperties();
	int score = 0;

	std::unordered_set<std::string_view> avaliableExtensions;
	std::ranges::for_each(extensions,
		[&avaliableExtensions](const auto extension)
		{
			avaliableExtensions.insert(extension.extensionName);
		});

	if (avaliableExtensions.count(vk::KHRRayTracingPipelineExtensionName)) score += 200;
	if (avaliableExtensions.count(vk::KHRAccelerationStructureExtensionName)) score += 100;

	if (avaliableExtensions.count(vk::EXTMeshShaderExtensionName)) score += 150;
	if (avaliableExtensions.count(vk::KHRDynamicRenderingExtensionName)) score += 50;
	if (avaliableExtensions.count(vk::KHRSynchronization2ExtensionName)) score += 30;
	if (avaliableExtensions.count(vk::EXTDescriptorIndexingExtensionName)) score += 100;
	if (avaliableExtensions.count(vk::KHRBufferDeviceAddressExtensionName)) score += 50;

	capabilities->extensions = extensions | std::ranges::to<std::unordered_set<vk::ExtensionProperties, ExtensionPropertiesHash>>();
	return score;
}

int PhysicalDeviceValidator::rateLimits(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto limits = physicalDevice.getProperties().limits;
	int score = 0;

	// === RENDERING ===
	score += limits.maxImageDimension2D / 512;
	if (limits.maxColorAttachments >= 8) score += 15;
	if (limits.maxViewportDimensions[0] >= 4096) score += 10;
	if (limits.maxViewports >= 2) score += 10;

	// === GEOMETRY ===
	if (limits.maxVertexInputAttributes >= 16) score += 10;
	if (limits.maxVertexInputBindings >= 4) score += 5;
	if (limits.maxVertexOutputComponents >= 128) score += 10;
	if (limits.maxFragmentInputComponents >= 128) score += 10;

	// === TESSELLATION & GEOMETRY ===
	if (limits.maxTessellationGenerationLevel >= 64) score += 15;
	if (limits.maxGeometryOutputVertices >= 256) score += 10;

	// === COMPUTE ===
	score += limits.maxComputeWorkGroupInvocations / 64;
	score += limits.maxPushConstantsSize / 16;
	if (limits.maxComputeWorkGroupCount[0] >= 65535) score += 15;
	if (limits.maxComputeWorkGroupSize[0] >= 128) score += 10;

	// === DESCRIPTORS ===
	if (limits.maxBoundDescriptorSets >= 8) score += 10;
	if (limits.maxPerStageDescriptorSamplers >= 32) score += 15;
	if (limits.maxPerStageDescriptorStorageBuffers >= 16) score += 10;
	if (limits.maxPerStageDescriptorStorageImages >= 8) score += 10;

	// === MSAA & QUALITY ===
	if (auxiliaryFunc::hasFlag(limits.framebufferColorSampleCounts,vk::SampleCountFlagBits::e4)) score += 10;
	if (auxiliaryFunc::hasFlag(limits.framebufferDepthSampleCounts,vk::SampleCountFlagBits::e4)) score += 10;
	if (limits.maxSamplerAnisotropy >= 16.0f) score += 10;

	// === ADVANCED ===
	if (limits.maxDrawIndirectCount >= 1000000) score += 10;
	if (limits.maxStorageBufferRange >= 134217728) score += 10;

	// === DEBUG & PROFILING ===
	if (limits.timestampPeriod > 0 && limits.timestampPeriod < 50) score += 20;
	if (limits.timestampComputeAndGraphics) score += 10;

	if (limits.timestampPeriod > 0 && limits.timestampPeriod < 50) score += 20;

	capabilities->limits = std::move(limits);
	return score;
}

int PhysicalDeviceValidator::rateApiVersion(const vk::PhysicalDevice& physicalDevice,
	physicalDeviceCapabilities* capabilities)
{
	auto physicalDeviceProperties = physicalDevice.getProperties();
	int score = 0;

	if (physicalDeviceProperties.apiVersion >= vk::ApiVersion13) score += 100;
	else if (physicalDeviceProperties.apiVersion >= vk::ApiVersion12) score += 75;
	else if (physicalDeviceProperties.apiVersion >= vk::ApiVersion11) score += 50;

	capabilities->driverVersion = physicalDeviceProperties.driverVersion;
	capabilities->apiVersion = physicalDeviceProperties.apiVersion;
	return score;
}

std::pair<int, physicalDeviceCapabilities> PhysicalDeviceValidator::ratePhysicalDevice(const vk::PhysicalDevice& physicalDevice)
{
	int score = 0;
	physicalDeviceCapabilities capabilities;

	score += this->rateDeviceType(physicalDevice, &capabilities);
	score += this->rateMemorySize(physicalDevice, &capabilities);
	score += this->rateModernFeatures(physicalDevice, &capabilities);
	score += this->rateExtension(physicalDevice, &capabilities);
	score += this->rateLimits(physicalDevice, &capabilities);
	score += this->rateApiVersion(physicalDevice, &capabilities);

	return std::pair(score, capabilities);
}

std::pair<vk::PhysicalDevice, physicalDeviceCapabilities> PhysicalDeviceValidator::pickPhysicalDevice(
	const vk::Instance& instance, const vk::SurfaceKHR& surface)
{
	auto physicalDevices = instance.enumeratePhysicalDevices();

	if (physicalDevices.empty())
	{
		throw std::runtime_error("Failed to find GPUs with Vulkan support");
	}

	std::vector<PhysicalDeviceCandidate> candidates;
	std::vector<std::pair<vk::PhysicalDevice, Result>> rejectedGPUs;

	for (const auto& physicalDevice : physicalDevices)
	{
		auto physicalDeviceProperties = physicalDevice.getProperties();

		if (auto result = this->checkPhysicalDeviceMinRequirements(physicalDevice, surface);
			!result.ok())
		{
			rejectedGPUs.emplace_back( std::pair(physicalDevice, result) );
			continue;
		}
		else
		{
			auto candidateInfo = this->ratePhysicalDevice(physicalDevice);
			candidates.emplace_back( PhysicalDeviceCandidate( std::move(physicalDevice), std::move(result.warnings),
				std::move(candidateInfo.first), std::move(candidateInfo.second) ));
		}
	}

	if (candidates.empty())
	{
		std::cerr << "[FATAL ERROR] All GPUs are rejected\n\n";
		std::ranges::for_each(rejectedGPUs,
			[](const auto& GPU)
			{
				const auto physicalDeviceProperties = GPU.first.getProperties();
				std::cerr << "[" << physicalDeviceProperties.deviceName.data() << "]" 
					<< " [REJECT] Doesn't pass minimum requirements:\n";

				std::ranges::for_each(GPU.second.errors,
					[](const auto& error)
					{
						std::cerr << "[ERROR] " << error << "\n";
					});
				std::cerr << "\n\n";
			});
		throw std::runtime_error("All GPUs are rejected");
	}
	else if (!rejectedGPUs.empty())
	{
		std::cout << "[WARNING] Some of GPUs are rejected\n\n";

		std::ranges::for_each(rejectedGPUs,
			[](const auto& GPU)
			{
				const auto physicalDeviceProperties = GPU.first.getProperties();
				std::cerr << "[" << physicalDeviceProperties.deviceName.data() << "]" 
					<< " [REJECT] Doesn't pass minimum requirements:\n";
				
				std::ranges::for_each(GPU.second.errors,
					[](const auto& error)
					{
						std::cout << "[ERROR] " << error << "\n";
					});
			});
	}

	std::ranges::sort(candidates, std::greater{}, &PhysicalDeviceCandidate::score);
	PhysicalDeviceCandidate& bestCandidate = candidates.front();

	if (!bestCandidate.warnings.empty())
	{
		const auto physicalDeviceProperties = bestCandidate.physicalDevice.getProperties();

		std::cout << "[" << physicalDeviceProperties.deviceName.data() << "]" 
			<< " [WARNING] The selected GPU doesn't support some features:\n";;

		std::ranges::for_each(bestCandidate.warnings,
			[](const auto& warning)
			{
				std::cout << "[WARNING] " << warning << "\n";
			});
	}

	return std::pair(bestCandidate.physicalDevice, bestCandidate.capabilities);
}