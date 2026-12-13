#include "Logger.h"
#include "Processes.h"
#include "HardwareInfo.h"
#include "Telemetry.h"
#include "Detection.h"

#include <chrono>
#include <string>
#include <thread>

//Usage: Gameplay-Behavior-Monitor.exe [telemetry.csv]
int main(int argc, char* argv[])
{
    const std::string telemetryPath{ argc > 1 ? argv[1] : "SampleTelemetry.csv" };
    const auto start{ std::chrono::steady_clock::now() };

    Logger::init("monitor.log");

    //The system checks don't depend on the gameplay checks, so they run side by side
    std::jthread systemChecks{ []() {
        hardwareInfo();
        blackListedProcesses();
    } };

    const PlayerTelemetry players{ loadTelemetry(telemetryPath) };
    const int violations{ analyzePlayers(players) };

    systemChecks.join();

    const auto elapsed{ std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start) };
    Logger::info("Analyzed " + std::to_string(players.size()) + " players, found "
        + std::to_string(violations) + " violations in " + std::to_string(elapsed.count()) + " ms");

    Logger::end();

    return players.empty() ? 1 : 0;
}
