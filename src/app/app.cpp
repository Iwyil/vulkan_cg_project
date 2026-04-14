#include "gpu/context.h"
#define VK_NO_PROTOTYPES
#include "app.h"
#include "utils/error_utils.h"
#include "volk.h"
#include "vulkan/vulkan.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

namespace app {
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) | csdl("init", false);
    SDL_Vulkan_LoadLibrary(NULL) | csdl(false);
    volkInitialize() | cvk();

    GPU::Context gpu_context{};
    gpu_context.create_device();

    SDL_Quit();
    return 0;
}
} // namespace app
