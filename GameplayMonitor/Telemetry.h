#pragma once
#include <map>
#include <string>
#include <vector>

//One recorded moment of one player's gameplay
struct TelemetrySample {
	long long timeMs;	//milliseconds since the session started
	double x;			//position in meters
	double y;
	int inputs;			//button presses since this player's previous sample
	long long score;	//total score so far
};

using PlayerTelemetry = std::map<std::string, std::vector<TelemetrySample>>;

//Reads CSV rows of: player,time_ms,x,y,inputs,score
//Bad rows are logged and skipped. Samples are sorted by time for each player.
PlayerTelemetry loadTelemetry(const std::string& path);
