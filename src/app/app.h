#pragma once
#include "defs.h"
#include "gpu/context.h"
#include <SDL3/SDL.h>

namespace app {
int main(int argc, char **argv);

class App {
public:
  void create_window();

private:
  std::vector<SDL_Window *> _windows;
  std::unique_ptr<GPU::Context> _gpu_context;
};
} // namespace app
