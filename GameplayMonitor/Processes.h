#pragma once
#include <string>

void listProcesses();

//Blacklist file: one process name per line, upper/lower case ignored, lines starting with # skipped
void blackListedProcesses(const std::string& blacklistPath = "Blacklist.txt");
