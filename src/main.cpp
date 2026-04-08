#include "app/app.h"
// #include <backward.hpp>
#include "cpptrace/from_current.hpp"
#include "fmt/format.h"
#include "quill/Backend.h"
#include "quill/Frontend.h"
#include "quill/sinks/ConsoleSink.h"
#include <iostream>

// backward::SignalHandling sh;
quill::Logger *g_logger;

int main(int argc, char **argv) {
  CPPTRACE_TRY {
    quill::Backend::start();
    quill::ConsoleSinkConfig csc;
    csc.set_colour_mode(quill::ConsoleSinkConfig::ColourMode::Always);
    csc.set_stream("stderr");
    auto console_sink = quill::Frontend::create_or_get_sink<quill::ConsoleSink>(
        "sink_id_1", csc);
    g_logger =
        quill::Frontend::create_or_get_logger("root", std::move(console_sink));
    g_logger->set_log_level(quill::LogLevel::TraceL3);
    LOG_TRACE_L3(g_logger, "This is a log trace l3 example {}", 1);
    LOG_TRACE_L2(g_logger, "This is a log trace l2 example {} {}", 2, 2.3);
    LOG_TRACE_L1(g_logger, "This is a log trace l1 {} example", "string");
    LOG_DEBUG(g_logger, "This is a log debug example {}", 4);
    LOG_INFO(g_logger, "This is a log info example {}", 5);
    LOG_WARNING(g_logger, "This is a log warning example {}", 6);
    LOG_ERROR(g_logger, "This is a log error example {}", 7);
    LOG_CRITICAL(g_logger, "This is a log critical example {}", 118);
    g_logger->flush_log();
    return app::main(argc, argv);
  }
  CPPTRACE_CATCH(const std::exception &e) {
    fmt::println("Exception: {}", e.what());
    cpptrace::from_current_exception().print(std::cerr, true);
  }
}
