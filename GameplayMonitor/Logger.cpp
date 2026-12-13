#include "Logger.h"

#define NOMINMAX
#include <windows.h>

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <thread>


std::mutex Logger::logMutex{};
std::ofstream Logger::logFile{};
std::string Logger::filePath{ "monitor.log" };
std::uintmax_t Logger::fileSize{ 0 };
std::uintmax_t Logger::maxSize{ 1024 * 1024 };
int Logger::backups{ 3 };


void Logger::init(const std::string& filepath, std::uintmax_t maxFileSize, int maxBackups)
{
    std::lock_guard<std::mutex> lock{ logMutex };

    filePath = filepath;
    maxSize = maxFileSize;
    backups = maxBackups;

    openFile();

    if (!logFile.is_open())
    {
        std::cerr << "Logger failed to open log file: " << filePath << "\n";
        return;
    }

    const std::string line{ "----- Logger initialized -----\n" };
    logFile << line;
    logFile.flush();
    fileSize += line.size();
}

void Logger::end()
{
    std::lock_guard<std::mutex> lock{ logMutex };

    if (!logFile.is_open())
        return;

    logFile << "----- Logger Ended -----\n";
    logFile.flush();
    logFile.close();
}

//Binary mode so the bytes written match the size we count
void Logger::openFile()
{
    if (logFile.is_open())
        logFile.close();
    logFile.clear();

    logFile.open(filePath, std::ios::app | std::ios::binary);

    std::error_code failed;
    fileSize = std::filesystem::file_size(filePath, failed);
    if (failed)
        fileSize = 0;
}

//monitor.log.2 -> monitor.log.3, monitor.log.1 -> monitor.log.2, monitor.log -> monitor.log.1
//If a rename fails (file open elsewhere) we keep appending to the current file, so nothing is lost
void Logger::rotate()
{
    logFile.close();

    std::error_code ignored;
    for (int i = backups - 1; i >= 1; i--)
    {
        std::filesystem::rename(filePath + "." + std::to_string(i),
            filePath + "." + std::to_string(i + 1), ignored);
    }

    if (backups > 0)
        std::filesystem::rename(filePath, filePath + ".1", ignored);
    else
        std::filesystem::remove(filePath, ignored);

    openFile();
}

//Gets current date and time
static std::string getCurTime()
{

    auto getTime{ std::chrono::system_clock::now() };

    std::time_t timeNow{ std::chrono::system_clock::to_time_t(getTime) };

    std::tm localTime{};
    localtime_s(&localTime, &timeNow);

    std::ostringstream oss;
    oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");

    return oss.str();

}

//Prints: "[timestamp] [thread id] [log level] message"
void Logger::write(LogLevels level, const std::string& message)
{
    std::ostringstream oss;
    oss << "[" << getCurTime() << "] "
        << "[thread " << std::this_thread::get_id() << "] "
        << "[" << logLevelToText(level) << "] "
        << message << "\n";
    const std::string line{ oss.str() };

    std::lock_guard<std::mutex> lock{ logMutex };

    writeToConsole(level, line);

    if (!logFile.is_open())
        return;

    if (fileSize > 0 && fileSize + line.size() > maxSize)
        rotate();

    logFile << line;
    logFile.flush();
    fileSize += line.size();
}

//Color is only applied to a real console, so redirected output stays plain text
void Logger::writeToConsole(LogLevels level, const std::string& line)
{
    HANDLE console{ GetStdHandle(STD_OUTPUT_HANDLE) };
    CONSOLE_SCREEN_BUFFER_INFO original{};

    if (!GetConsoleScreenBufferInfo(console, &original))
    {
        std::cout << line << std::flush;
        return;
    }

    WORD color{ original.wAttributes };
    switch (level)
    {
    case LogLevels::info:     break;
    case LogLevels::warn:     color = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
    case LogLevels::error:    color = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
    case LogLevels::detected: color = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
    }

    SetConsoleTextAttribute(console, color);
    std::cout << line << std::flush;
    SetConsoleTextAttribute(console, original.wAttributes);
}

std::string Logger::logLevelToText(LogLevels level)
{
    switch (level)
    {
    case LogLevels::info:     return "INFO";
    case LogLevels::warn:     return "WARN";
    case LogLevels::error:    return "ERROR";
    case LogLevels::detected: return "DETECTED";
    default:                 return "UNKNOWN";
    }
}


//api
void Logger::info(const std::string& message)
{
    write(LogLevels::info, message);
}

void Logger::warn(const std::string& message)
{
    write(LogLevels::warn, message);
}

void Logger::error(const std::string& message)
{
    write(LogLevels::error, message);
}

void Logger::detected(const std::string& message)
{
    write(LogLevels::detected, message);
}
