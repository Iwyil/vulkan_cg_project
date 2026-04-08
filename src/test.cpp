#include "quill/Backend.h"
#include "quill/Frontend.h"
#include "quill/sinks/ConsoleSink.h"
#include "utils/error_utils.h"
#include <catch2/catch_test_macros.hpp>
#include <vulkan/vulkan_core.h>

TEST_CASE("Test (should fail)", "[test]") { REQUIRE(false); }

TEST_CASE("Test (should pass)", "[test]") { REQUIRE(true); }

VkResult hypothetical_vk_function(VkResult res) { return res; }

TEST_CASE("Vulakn Handlers", "[test]") {
  quill::Logger *logger;
  quill::Backend::start();
  quill::ConsoleSinkConfig csc;
  csc.set_colour_mode(quill::ConsoleSinkConfig::ColourMode::Always);
  csc.set_stream("stderr");
  auto console_sink =
      quill::Frontend::create_or_get_sink<quill::ConsoleSink>("sink_id_1", csc);
  logger =
      quill::Frontend::create_or_get_logger("root", std::move(console_sink));
  logger->set_log_level(quill::LogLevel::TraceL3);

  chkVk.set_logger("root");

  REQUIRE_NOTHROW(hypothetical_vk_function(VK_SUCCESS) | chkVk("No Vulkan Error")
    );
  REQUIRE_NOTHROW(hypothetical_vk_function(VK_NOT_READY) | chkVk("Test Error - should only log")
    );
  REQUIRE_THROWS(
    hypothetical_vk_function(VK_TIMEOUT) | chkVk("Test Error - should log and throw", false)
    );
}