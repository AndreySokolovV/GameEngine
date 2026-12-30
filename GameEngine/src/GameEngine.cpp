#pragma once

#include "BasicIncludes.h"
#include "EngineCore.h"

int main()
{
    glfwInit();

    {
        GameEngine::Core::EngineCore core;

        try
        {
            core.run();
        }
        catch (std::exception& e)
        {
            std::cerr << e.what() << "\n";
            return EXIT_FAILURE;
        }
    }

    glfwTerminate();

    return EXIT_SUCCESS;
}