#include <base/config/engineSettings.h>
#include <base/diagnostics/logMacros.h>

int main() {
    bfrost::Config settings;
    if (!bfrost::LoadEngineSettings(settings)) {
        BFROST_LOG_WARN(Game, "running with default settings");
    }

    BFROST_LOG_INFO(Game, "Hello from Blackfrost");
    BFROST_LOG_TRACE(Game, "example trace frame={}", 1);
    BFROST_LOG_WARN(Game, "example warning id={}", 42);
    BFROST_LOG_ERROR(Game, "example error code={}", 7);
    BFROST_LOG_CRITICAL(Game, "example critical reason={}", "none");
    return 0;
}
