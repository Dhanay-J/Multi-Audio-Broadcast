#include "utils/logger.hpp"
#include "core/broadcaster.hpp"
#include "gui/ui.hpp"

int main()
{
    BLogger::initCli();
    BLogger::initGui();

    BLogger::cli()->info("Starting Multi Audio Broadcast");

    Broadcaster broadcaster;
    if (!broadcaster.initContext())
    {
        BLogger::cli()->error("Audio context init failed");
        return 1;
    }

    Ui ui(broadcaster);
    ui.run();

    BLogger::cli()->info("Exiting");
    return 0;
}