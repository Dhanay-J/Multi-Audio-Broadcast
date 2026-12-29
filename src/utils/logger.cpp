
#include "utils/logger.hpp"
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/ringbuffer_sink.h>

std::shared_ptr<spdlog::logger> BLogger::s_cli;
std::shared_ptr<spdlog::logger> BLogger::s_gui;

void BLogger::initCli(const std::string &name)
{
    auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    s_cli = std::make_shared<spdlog::logger>(name, sink);
    s_cli->set_level(spdlog::level::info);
    s_cli->set_pattern("[%H:%M:%S] [%^%l%$] %v");
    spdlog::register_logger(s_cli);
}

void BLogger::initGui(const std::string &name, size_t ringSize)
{
    auto sink = std::make_shared<spdlog::sinks::ringbuffer_sink_mt>(ringSize);
    s_gui = std::make_shared<spdlog::logger>(name, sink);
    s_gui->set_level(spdlog::level::info);
    s_gui->set_pattern("[%H:%M:%S] %v");
    spdlog::register_logger(s_gui);
}

std::shared_ptr<spdlog::logger> BLogger::cli() { return s_cli; }
std::shared_ptr<spdlog::logger> BLogger::gui() { return s_gui; }

std::vector<std::string> BLogger::getGuiLogs()
{
    if (!s_gui)
        return {};
    auto sink = std::dynamic_pointer_cast<spdlog::sinks::ringbuffer_sink_mt>(
        s_gui->sinks().front());
    if (!sink)
        return {};
    return sink->last_formatted();
}