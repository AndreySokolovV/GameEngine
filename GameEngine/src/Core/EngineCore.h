#pragma once

#include "BasicIncludes.h"
#include "PhysicalDeviceValidator.h"
#include "AuxiliaryHeader.h"
#include "DeviceCreator.h"
#include "SwapchainCreator.h"

#include <memory>
#include <vector>
#include <string>
#include <string_view>
#include <expected>
#include <algorithm>
#include <ranges>
#include <unordered_set>

namespace GameEngine::Core
{
    namespace auxiliaryFunc = GameEngine::Auxiliary::Functions;

    struct GLFWwindowDeliter
    {
        void operator()(GLFWwindow* window) const
        {
            if (window)
            {
                glfwDestroyWindow(window);
            }
        }
    };

    using GLFWwindowPtr = std::unique_ptr<GLFWwindow, GLFWwindowDeliter>;

    class EngineCore
    {
    public:

        void run();

        uint16_t getWindowWidth() const { return this->width; }
        uint16_t getWindowHeight() const { return this->height; }

        GLFWwindow* getGLFWwindow() const { return this->window.get(); }

        const vk::raii::Context& getContext() const { return this->context; }

        const vk::raii::Instance& getInstance() const { return this->instance; }

        const vk::raii::SurfaceKHR& getSurface() const { return this->surface; }

        const PhysicalDeviceCapabilities& getPhysicalDeviceCapabilities() const { return this->physicalDeviceCapabilities; }

        const vk::raii::PhysicalDevice& getPhysicalDevice() const { return this->physicalDevice; }

        const vk::raii::Device& getDevice() const { return this->device; }

        const vk::raii::Queue& getGraphicsQueue() const { return this->graphicsQueue; }

        const vk::raii::Queue& getPresentQueue() const { return this->presentQueue; }

        const vk::raii::SwapchainKHR& getSwapchain() const { return this->swapchain; }

    private:

        const uint16_t width = 800;
        const uint16_t height = 600;

        GLFWwindowPtr window{ nullptr };

        const vk::raii::Context context;
        vk::raii::Instance instance{ nullptr };
        vk::raii::SurfaceKHR surface{ nullptr };

#ifndef NDEBUG
        vk::raii::DebugUtilsMessengerEXT debugMessenger{ nullptr };
#endif

        PhysicalDeviceCapabilities physicalDeviceCapabilities{};
        vk::raii::PhysicalDevice physicalDevice{ nullptr };

        vk::raii::Device device{ nullptr };
        vk::raii::Queue graphicsQueue{ nullptr };
        vk::raii::Queue presentQueue{ nullptr };

        vk::raii::SwapchainKHR swapchain{ nullptr };

    private:

        void setGLFWwindow(GLFWwindow* window) { this->window.reset(window); }

        void setInstance(const vk::raii::Context& context, const vk::InstanceCreateInfo& createInfo)
        {
            this->instance = vk::raii::Instance(context, createInfo);
        }

        void setSurface(const vk::SurfaceKHR surface) 
        { 
            this->surface = vk::raii::SurfaceKHR(this->instance, surface); 
        }

#ifndef NDEBUG
        void setDebugMessenger(const vk::DebugUtilsMessengerCreateInfoEXT& debugCreateInfo)
        {
            this->debugMessenger = vk::raii::DebugUtilsMessengerEXT(this->instance, debugCreateInfo);
        }
#endif

        void setPhysicalDeviceCapabilities(PhysicalDeviceCapabilities capabiblites)
        {
            this->physicalDeviceCapabilities = capabiblites;
        }

        void setPhysicalDevice(const vk::PhysicalDevice physicalDevice)
        {
            this->physicalDevice = vk::raii::PhysicalDevice(this->instance, physicalDevice);
        }

        void setDevice(const vk::Device device)
        {
            this->device = vk::raii::Device(this->physicalDevice, device);
        }

        void setGraphicsQueue(const uint32_t queueFamilyIndex, const uint32_t queueIndex)
        {
            this->graphicsQueue = vk::raii::Queue(this->device, queueFamilyIndex, queueIndex);
        }

        void setPresentQueue(const uint32_t queueFamilyIndex, const uint32_t queueIndex)
        {
            this->presentQueue = vk::raii::Queue(this->device, queueFamilyIndex, queueIndex);
        }

        void setSwapchain(const vk::SwapchainKHR swapchain)
        {
            this->swapchain = vk::raii::SwapchainKHR(this->device, swapchain);
        }

        static std::vector<const char*> queryRequiredExtensions();
        static std::expected<void, std::string> checkValidationLayerSupport(const vk::raii::Context& context);

        void createInstance(const vk::raii::Context& context);
        void createDebugMessenger();
        void createSurface(const vk::raii::Instance& instance, GLFWwindow* window);
        void pickPhysicalDevice(
            const vk::raii::Instance& instance, 
            const vk::raii::SurfaceKHR& surface);
        void createDevice(
            const vk::raii::PhysicalDevice& physicalDevice,
            const vk::raii::SurfaceKHR& surface,
            const PhysicalDeviceCapabilities& capabilities);

        void createSwapchain(
            const vk::raii::PhysicalDevice& physicalDevice,
            const vk::raii::Device& device,
            const vk::raii::SurfaceKHR& surface,
            GLFWwindow* window);

        static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
            vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
            vk::DebugUtilsMessageTypeFlagsEXT messageTypes,
            const vk::DebugUtilsMessengerCallbackDataEXT* callbackData,
            void* userData);

        void initGLFWwindow();
        void initVulkan();
        void mainLoop();

    };

}