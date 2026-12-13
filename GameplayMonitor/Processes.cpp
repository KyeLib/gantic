#include "Processes.h"
#include "Logger.h"

#define NOMINMAX
#include <windows.h>
#include <TlHelp32.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <string>
#include <unordered_set>
#include <vector>

struct Process {
    std::string name;
    DWORD pid;
};

//Windows gives UTF-16 names, the logger and blacklist use UTF-8
static std::string toUtf8(const wchar_t* text)
{
    const int size{ WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr) };
    if (size <= 1)
        return {};

    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    result.pop_back(); //drop the null terminator
    return result;
}

static std::string toLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

static std::vector<Process> getProcesses()
{
    std::vector<Process> processes;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        Logger::error("Failed to list processes, error code " + std::to_string(GetLastError()));
        return processes;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snapshot, &entry)) {
        do {
            processes.push_back({ toUtf8(entry.szExeFile), entry.th32ProcessID });
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return processes;
}

//list running processes
void listProcesses() {

    for (const Process& process : getProcesses())
    {
        Logger::info("Process detected: " + process.name + " (PID: " + std::to_string(process.pid) + ")");
    }

}

//Checks running processes then compares name to those in the blacklist and warns of blacklisted program
void blackListedProcesses(const std::string& blacklistPath) {

    std::ifstream file(blacklistPath);
    if (!file.is_open())
    {
        Logger::error("Failed to open " + blacklistPath);
        return;
    }

    std::unordered_set<std::string> blacklist;
    std::string line;
    while (std::getline(file, line))
    {
        if (line.starts_with("\xEF\xBB\xBF")) //UTF-8 marker some editors add
            line.erase(0, 3);

        const size_t first{ line.find_first_not_of(" \t\r") };
        if (first == std::string::npos || line[first] == '#')
            continue;

        const size_t last{ line.find_last_not_of(" \t\r") };
        blacklist.insert(toLower(line.substr(first, last - first + 1)));
    }

    const std::vector<Process> processes{ getProcesses() };
    for (const Process& process : processes)
    {
        if (blacklist.contains(toLower(process.name)))
        {
            Logger::detected("Blacklisted process detected: " + process.name + " (PID: " + std::to_string(process.pid) + ")");
        }
    }

    Logger::info("Checked " + std::to_string(processes.size()) + " processes against "
        + std::to_string(blacklist.size()) + " blacklisted names");

}
