#include "gpu/context.h"
#define VK_NO_PROTOTYPES
#include "app.h"
#include "system/window.h"
#include "utils/error_utils.h"
#include "volk.h"
#include "vulkan/vulkan.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <thread>
#include <chrono>
namespace app {
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) | csdl("init", false);
    SDL_Vulkan_LoadLibrary(NULL) | csdl(false);
    volkInitialize() | cvk();

    // TODO: implement an engine or app class and move GPU::Context and
    // vector<window> inside it
    {
        using namespace std::chrono_literals;
        std::vector<System::Window> windows{};
        windows.emplace_back("VVULKAN", 1280, 720, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
        GPU::Context gpu_context{};
        gpu_context.create_device();
        gpu_context.create_vulkan_surface_window(windows[0].raw_ptr());
        
        std::this_thread::sleep_for(4000ms);
    }
    SDL_Quit();
    return 0;
}
} // namespace app
