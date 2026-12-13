#include "Telemetry.h"
#include "Logger.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <sstream>

//The whole field has to be a number, so "12abc" is rejected
template <typename Number>
static bool parseNumber(const std::string& text, Number& value)
{
    const char* end{ text.data() + text.size() };
    const auto result{ std::from_chars(text.data(), end, value) };
    return result.ec == std::errc{} && result.ptr == end;
}

static bool parseRow(const std::string& line, std::string& player, TelemetrySample& sample)
{
    std::vector<std::string> fields;
    std::istringstream stream{ line };
    std::string field;
    while (std::getline(stream, field, ','))
        fields.push_back(field);

    if (fields.size() != 6 || fields[0].empty())
        return false;

    player = fields[0];

    //"nan" and "inf" parse as numbers but would slip past every speed check
    return parseNumber(fields[1], sample.timeMs) && sample.timeMs >= 0
        && parseNumber(fields[2], sample.x) && std::isfinite(sample.x)
        && parseNumber(fields[3], sample.y) && std::isfinite(sample.y)
        && parseNumber(fields[4], sample.inputs) && sample.inputs >= 0
        && parseNumber(fields[5], sample.score);
}

PlayerTelemetry loadTelemetry(const std::string& path)
{
    PlayerTelemetry players;

    std::ifstream file(path);
    if (!file.is_open())
    {
        Logger::error("Failed to open telemetry file: " + path);
        return players;
    }

    std::string line;
    for (int lineNumber = 1; std::getline(file, line); lineNumber++)
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line.empty() || (lineNumber == 1 && line.find("time_ms") != std::string::npos))
            continue;

        std::string player;
        TelemetrySample sample{};
        if (parseRow(line, player, sample))
            players[player].push_back(sample);
        else
            Logger::warn("Skipped bad telemetry on line " + std::to_string(lineNumber) + " of " + path);
    }

    for (auto& [player, samples] : players)
    {
        std::stable_sort(samples.begin(), samples.end(),
            [](const TelemetrySample& a, const TelemetrySample& b) { return a.timeMs < b.timeMs; });
    }

    return players;
}
