#include "Detection.h"
#include "Logger.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <thread>

static constexpr long long windowMs{ 1000 };

//Joins samples in a row that are over the limit into one violation, so one cheat is not logged 50 times
static void checkLimit(std::vector<Violation>& violations, bool& active, const std::string& type,
    long long startMs, long long endMs, double value, double limit)
{
    if (value <= limit)
    {
        active = false;
        return;
    }

    if (active)
    {
        violations.back().endMs = endMs;
        violations.back().peak = std::max(violations.back().peak, value);
        return;
    }

    violations.push_back({ type, startMs, endMs, value, limit });
    active = true;
}

//Counts inputs over the last second. Catches auto-clickers and macros.
std::vector<Violation> detectInputRate(const std::vector<TelemetrySample>& samples, double maxPerSecond)
{
    std::vector<Violation> violations;
    bool active{ false };
    size_t oldest{ 0 };
    double inputs{ 0 };

    for (const TelemetrySample& sample : samples)
    {
        inputs += sample.inputs;
        while (samples[oldest].timeMs <= sample.timeMs - windowMs)
            inputs -= samples[oldest++].inputs;

        checkLimit(violations, active, "Input rate (inputs/s)", samples[oldest].timeMs, sample.timeMs, inputs, maxPerSecond);
    }

    return violations;
}

//Speed between each pair of samples. Catches speed hacks and teleports.
std::vector<Violation> detectMovement(const std::vector<TelemetrySample>& samples, double maxSpeed)
{
    std::vector<Violation> violations;
    bool active{ false };

    for (size_t i = 1; i < samples.size(); i++)
    {
        const TelemetrySample& before{ samples[i - 1] };
        const TelemetrySample& now{ samples[i] };

        //Two samples in the same millisecond still get a speed, so a teleport can't hide there
        const double seconds{ std::max(now.timeMs - before.timeMs, 1LL) / 1000.0 };
        const double speed{ std::hypot(now.x - before.x, now.y - before.y) / seconds };

        checkLimit(violations, active, "Movement speed (m/s)", before.timeMs, now.timeMs, speed, maxSpeed);
    }

    return violations;
}

//Score gained over the last second. Catches edited scores.
std::vector<Violation> detectScoreGain(const std::vector<TelemetrySample>& samples, double maxPerSecond)
{
    std::vector<Violation> violations;
    bool active{ false };
    size_t oldest{ 0 };

    for (size_t i = 1; i < samples.size(); i++)
    {
        //Always compare with at least the previous sample, even after a gap in the recording
        while (oldest + 1 < i && samples[oldest].timeMs < samples[i].timeMs - windowMs)
            oldest++;

        const double seconds{ std::max(samples[i].timeMs - samples[oldest].timeMs, windowMs) / 1000.0 };
        const double gain{ (static_cast<double>(samples[i].score) - static_cast<double>(samples[oldest].score)) / seconds };

        checkLimit(violations, active, "Score gain (points/s)", samples[oldest].timeMs, samples[i].timeMs, gain, maxPerSecond);
    }

    return violations;
}

static int analyzePlayer(const std::string& player, const std::vector<TelemetrySample>& samples, const DetectionLimits& limits)
{
    int count{ 0 };

    for (const auto& violations : { detectInputRate(samples, limits.maxInputsPerSecond),
        detectMovement(samples, limits.maxSpeed),
        detectScoreGain(samples, limits.maxScorePerSecond) })
    {
        for (const Violation& violation : violations)
        {
            std::ostringstream message;
            message << std::fixed << std::setprecision(1)
                << player << ": " << violation.type << " peaked at " << violation.peak
                << ", limit " << violation.limit
                << " (" << violation.startMs << "-" << violation.endMs << " ms)";
            Logger::detected(message.str());
            count++;
        }
    }

    if (count == 0)
        Logger::info(player + ": no violations in " + std::to_string(samples.size()) + " samples");

    return count;
}

int analyzePlayers(const PlayerTelemetry& players, const DetectionLimits& limits)
{
    std::vector<PlayerTelemetry::const_iterator> queue;
    for (auto player = players.begin(); player != players.end(); ++player)
        queue.push_back(player);

    std::atomic<size_t> next{ 0 };
    std::atomic<int> total{ 0 };

    //Each worker takes the next player until none are left
    auto work = [&]() {
        for (size_t i = next++; i < queue.size(); i = next++)
            total += analyzePlayer(queue[i]->first, queue[i]->second, limits);
    };

    const size_t cores{ std::max(std::thread::hardware_concurrency(), 1u) };
    std::vector<std::jthread> workers;
    for (size_t i = 0; i < std::min(cores, queue.size()); i++)
        workers.emplace_back(work);
    workers.clear(); //waits for every worker to finish

    return total;
}
