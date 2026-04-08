#include "app.h"
#include <stdexcept>

namespace app {
int main(int argc, char **argv) {
  throw std::runtime_error("Expected");
  return 0;
}
} // namespace app
