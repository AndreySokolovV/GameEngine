#pragma once

#include "BasicIncludes.h"
#include "PhysicalDeviceValidator.h"

#include <memory>
#include <vector>
#include <string>
#include <string_view>
#include <expected>
#include <algorithm>
#include <ranges>
#include <unordered_set>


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

    uint32_t getWindowWidth() const { return this->width; }
    uint32_t getWindowHeight() const { return this->height; }
    
    GLFWwindow* getGLFWwindow() const { return this->window.get(); }
    void setGLFWwindow(GLFWwindow* window) { this->window.reset(window); }

    const vk::raii::Context& getContext() const { return this->context; }

    vk::Instance getVulkanInstance() const { return *this->instance; }
    void setVulkanInstance(const vk::raii::Context& context, const vk::InstanceCreateInfo& createInfo)
    {
        this->instance = vk::raii::Instance(context, createInfo);
    }

    vk::SurfaceKHR getSurface() const { return *this->surface; }
    void setSurface(const vk::SurfaceKHR& surface) { this->surface = vk::raii::SurfaceKHR(this->instance, surface); }

#ifndef NDEBUG
    void setDebugMessenger(const vk::DebugUtilsMessengerCreateInfoEXT& debugCreateInfo)
    {
        this->debugMessenger = vk::raii::DebugUtilsMessengerEXT(this->instance, debugCreateInfo);
    }
#endif

    physicalDeviceCapabilities getPhysicalDeviceCapabilities() const { return this->physicalDeviceCapabilities; }
    void setPhysicalDeviceCapabilities(physicalDeviceCapabilities capabiblites) 
    {
        this->physicalDeviceCapabilities = capabiblites;
    }

    vk::PhysicalDevice getPhysicalDevice() const { return *this->physicalDevice; }
    void setPhysicalDevice(const vk::PhysicalDevice& physicalDevice) 
    {
        this->physicalDevice = vk::raii::PhysicalDevice(this->instance, physicalDevice);
    }

private:

    const uint32_t width = 800;
    const uint32_t height = 600;

    GLFWwindowPtr window{ nullptr };

    const vk::raii::Context context;
    vk::raii::Instance instance{ nullptr };
    vk::raii::SurfaceKHR surface{ nullptr };

#ifndef NDEBUG
    vk::raii::DebugUtilsMessengerEXT debugMessenger{ nullptr };
#endif

    physicalDeviceCapabilities physicalDeviceCapabilities{};
    vk::raii::PhysicalDevice physicalDevice{ nullptr };
    
private:

    void createVulkanInstance();
    void createDebugMessenger();
    void createVulkanSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();

    static VKAPI_ATTR vk::Bool32 VKAPI_CALL debugCallback(
        vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        vk::DebugUtilsMessageTypeFlagsEXT messageTypes,
        const vk::DebugUtilsMessengerCallbackDataEXT* callbackData,
        void* userData);

    void initGLFWwindow();
    void initVulkan();
    void mainLoop();

};