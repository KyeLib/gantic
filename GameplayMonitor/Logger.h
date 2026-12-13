#pragma once
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>

enum class LogLevels {
	info,
	warn,
	error,
	detected,
};

//Safe to call from several threads at once
class Logger
{

public:

	//When the file would grow past maxFileSize it is renamed to "<filepath>.1" and a new one is started.
	//Older files shift to .2, .3 and so on, and only maxBackups of them are kept.
	static void init(const std::string& filepath = "monitor.log",
		std::uintmax_t maxFileSize = 1024 * 1024,
		int maxBackups = 3);

	static void end();

	static void info(const std::string& message);
	static void warn(const std::string& message);
	static void error(const std::string& message);
	static void detected(const std::string& message);


private:

	static void write(LogLevels level, const std::string& message);
	static void writeToConsole(LogLevels level, const std::string& line);

	static void openFile();
	static void rotate();

	static std::string logLevelToText(LogLevels level);

	static std::mutex logMutex;
	static std::ofstream logFile;
	static std::string filePath;
	static std::uintmax_t fileSize;
	static std::uintmax_t maxSize;
	static int backups;

};
