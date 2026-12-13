#include "CppUnitTest.h"
#include "Logger.h"
#include "Processes.h"
#include "Telemetry.h"

#define NOMINMAX
#include <windows.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

//Only Assert, because the framework also has a class called Logger
using Microsoft::VisualStudio::CppUnitTestFramework::Assert;
namespace fs = std::filesystem;

//Gives each test an empty folder and deletes it afterwards. Also mutes the console so test results stay readable.
class TempFolder
{
public:
    TempFolder() : folder{ fs::temp_directory_path() / ("GameplayMonitorTests_" + std::to_string(GetCurrentProcessId())) }
    {
        fs::remove_all(folder);
        fs::create_directories(folder);
        console = std::cout.rdbuf(nullptr);
    }

    ~TempFolder()
    {
        Logger::end();
        std::cout.rdbuf(console);
        std::error_code ignored;
        fs::remove_all(folder, ignored);
    }

    std::string path(const std::string& name) const { return (folder / name).string(); }

    std::string write(const std::string& name, const std::string& text) const
    {
        std::ofstream{ path(name), std::ios::binary } << text;
        return path(name);
    }

    std::string read(const std::string& name) const
    {
        std::ifstream file{ path(name), std::ios::binary };
        return { std::istreambuf_iterator<char>{ file }, {} };
    }

private:
    fs::path folder;
    std::streambuf* console{ nullptr };
};

static int countText(const std::string& text, const std::string& wanted)
{
    int count{ 0 };
    for (size_t i = text.find(wanted); i != std::string::npos; i = text.find(wanted, i + wanted.size()))
        count++;
    return count;
}

TEST_CLASS(TelemetryTests)
{
public:

    TEST_METHOD(SamplesAreSortedByTime)
    {
        TempFolder temp;
        auto players{ loadTelemetry(temp.write("data.csv",
            "player,time_ms,x,y,inputs,score\r\na,200,3,4,5,6\r\na,100,1,1,0,0\r\n")) };

        Assert::AreEqual(size_t{ 2 }, players["a"].size());
        Assert::AreEqual(100LL, players["a"][0].timeMs);
        Assert::AreEqual(3.0, players["a"][1].x);
        Assert::AreEqual(6LL, players["a"][1].score);
    }

    TEST_METHOD(BadRowsAreSkipped)
    {
        const std::vector<std::string> badRows{
            "a,x,0,0,0,0",      //time is not a number
            "a,-1,0,0,0,0",     //negative time
            "a,1,nan,0,0,0",    //would pass every speed check
            "a,1,0,inf,0,0",
            "a,1,0,0,-5,0",     //negative inputs
            "a,1,0,0,5abc,0",
            "a,1,0,0",          //too few columns
            "a,1,0,0,1,0,7",    //too many columns
            ",1,0,0,1,0",       //no player
        };

        TempFolder temp;
        for (const std::string& row : badRows)
        {
            const auto players{ loadTelemetry(temp.write("bad.csv", row + "\n")) };
            Assert::IsTrue(players.empty(), std::wstring{ row.begin(), row.end() }.c_str());
        }
    }

    TEST_METHOD(MissingFileGivesNoPlayers)
    {
        TempFolder temp;
        Assert::IsTrue(loadTelemetry(temp.path("missing.csv")).empty());
    }
};

TEST_CLASS(BlacklistTests)
{
public:

    TEST_METHOD(RunningProcessIsFoundInAnyCase)
    {
        //Windows always runs a process named "System"
        TempFolder temp;
        Logger::init(temp.path("test.log"));
        blackListedProcesses(temp.write("list.txt", "\xEF\xBB\xBF# comment\r\n  sYSTEM \r\n\r\n"));

        const std::string log{ temp.read("test.log") };
        Assert::IsTrue(countText(log, "[DETECTED] Blacklisted process detected: System (PID: 4)") == 1);
        Assert::AreEqual(1, countText(log, "against 1 blacklisted names"));
    }

    TEST_METHOD(NameWithSpacesIsOneEntry)
    {
        TempFolder temp;
        Logger::init(temp.path("test.log"));
        blackListedProcesses(temp.write("list.txt", "no such cheat program.exe\n"));

        const std::string log{ temp.read("test.log") };
        Assert::AreEqual(0, countText(log, "[DETECTED]"));
        Assert::AreEqual(1, countText(log, "against 1 blacklisted names"));
    }

    TEST_METHOD(MissingFileIsLoggedOnce)
    {
        TempFolder temp;
        Logger::init(temp.path("test.log"));
        blackListedProcesses(temp.path("missing.txt"));

        Assert::AreEqual(1, countText(temp.read("test.log"), "[ERROR]"));
    }
};

TEST_CLASS(LoggerTests)
{
public:

    TEST_METHOD(NoLinesAreLostOrMixedAcrossThreads)
    {
        TempFolder temp;
        Logger::init(temp.path("test.log"));
        logFromManyThreads();
        Logger::end();

        Assert::AreEqual(800, countText(temp.read("test.log"), "[WARN] message\n"));
    }

    TEST_METHOD(RotationKeepsSizeAndBackupLimits)
    {
        TempFolder temp;
        Logger::init(temp.path("test.log"), 5000, 2);
        logFromManyThreads();

        for (const std::string name : { "test.log", "test.log.1", "test.log.2" })
        {
            Assert::IsTrue(fs::exists(temp.path(name)));
            Assert::IsTrue(fs::file_size(temp.path(name)) <= 5000);
        }
        Assert::IsFalse(fs::exists(temp.path("test.log.3")));
    }

private:

    static void logFromManyThreads()
    {
        std::vector<std::jthread> threads;
        for (int i = 0; i < 8; i++)
            threads.emplace_back([]() { for (int j = 0; j < 100; j++) Logger::warn("message"); });
    }
};
