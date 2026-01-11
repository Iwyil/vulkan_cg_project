#include "app.h"
#include <stdexcept>

namespace app {
int run(int argc, char **argv) {
  throw std::runtime_error("Expected");
  return 0;
}
} // namespace app
