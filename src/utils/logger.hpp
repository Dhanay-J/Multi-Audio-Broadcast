
#pragma once
#include <spdlog/spdlog.h>
#include <memory>
#include <string>
#include <vector>

class BLogger
{
public:
    static void initCli(const std::string &name = "cli");
    static void initGui(const std::string &name = "gui", size_t ringSize = 128);

    static std::shared_ptr<spdlog::logger> cli();
    static std::shared_ptr<spdlog::logger> gui();

    static std::vector<std::string> getGuiLogs();

private:
    static std::shared_ptr<spdlog::logger> s_cli;
    static std::shared_ptr<spdlog::logger> s_gui;
};