cmake_minimum_required (VERSION 4.0)

project(GameEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

find_path(GLM_VULKAN_PATH
    NAMES glm/glm.hpp
    PATHS
        $ENV{VULKAN_SDK}/Include
    NO_DEFAULT_PATH
)

if(GLM_VULKAN_PATH)
    message(STATUS "glm found in Vulkan SDK: ${GLM_VULKAN_PATH}")
    if(NOT TARGET glm::glm)
        add_library(glm::glm INTERFACE IMPORTED)
        set_target_properties(glm::glm PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${GLM_VULKAN_PATH}")
    endif()
else()
    message(STATUS "glm not found in Vulkan SDK. Switching to vcpkg")
    find_package(glm CONFIG REQUIRED)
    if(TARGET glm AND NOT TARGET glm::glm)
        add_library(glm::glm ALIAS glm)
    endif()
endif()

find_package(Vulkan REQUIRED)
find_package(glfw3  CONFIG REQUIRED)
find_package(imgui  CONFIG REQUIRED)

file(GLOB_RECURSE SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/*.cpp"
)

add_executable(GameEngine ${SOURCES})

target_include_directories(GameEngine PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/Core
    ${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/Vulkan
    ${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/Vulkan/Device
    ${CMAKE_CURRENT_SOURCE_DIR}/GameEngine/src/Vulkan/Swapchain
)

target_link_libraries(GameEngine PRIVATE 
    Vulkan::Vulkan 
    glm::glm
    glfw
    imgui::imgui
)

if(MSVC)
    target_compile_options(GameEngine PRIVATE /EHsc)
endif()
