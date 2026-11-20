add_executable (GameEngine 
    "GameEngine.cpp" 

    "EngineCore.h" 
    "EngineCore.cpp" 

    "PhysicalDeviceValidator.h"
    "PhysicalDeviceValidator.cpp"
    
    "BasicIncludes.h" 

    "AuxiliaryFunc.h"
    )

if(MSVC)
    target_compile_options(GameEngine PRIVATE /EHsc)
endif()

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

target_link_libraries(${PROJECT_NAME} PRIVATE 
    Vulkan::Vulkan 
    glm::glm
    glfw
    imgui::imgui
)