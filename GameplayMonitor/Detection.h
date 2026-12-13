#pragma once
#include "Telemetry.h"

#include <string>
#include <vector>

//The most a legitimate player should be able to do. Tune these for the game.
struct DetectionLimits {
	double maxInputsPerSecond{ 20 };
	double maxSpeed{ 10 };				//meters per second
	double maxScorePerSecond{ 500 };
};

//One stretch of time where a player stayed over a limit
struct Violation {
	std::string type;
	long long startMs;
	long long endMs;
	double peak;	//highest value seen
	double limit;
};

std::vector<Violation> detectInputRate(const std::vector<TelemetrySample>& samples, double maxPerSecond);
std::vector<Violation> detectMovement(const std::vector<TelemetrySample>& samples, double maxSpeed);
std::vector<Violation> detectScoreGain(const std::vector<TelemetrySample>& samples, double maxPerSecond);

//Runs every check on every player, using several threads, and logs what it finds.
//Returns the total number of violations.
int analyzePlayers(const PlayerTelemetry& players, const DetectionLimits& limits = {});
