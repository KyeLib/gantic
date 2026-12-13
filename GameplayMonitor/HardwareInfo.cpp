#include "HardwareInfo.h"
#include "Logger.h"

#define NOMINMAX
#include <windows.h>
#include <iphlpapi.h>

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#pragma comment(lib, "iphlpapi.lib") // Link to IP Helper API

void hardwareInfo() {

    HW_PROFILE_INFOA HwProfInfo{};
    if (GetCurrentHwProfileA(&HwProfInfo))
        Logger::info(std::string{ "Profile Guid = " } + HwProfInfo.szHwProfileGuid);
    else
        Logger::error("GetCurrentHwProfile failed");

    //Windows reports the size it needs, and it can grow between calls, so retry a few times
    ULONG bufferSize{ 16 * sizeof(IP_ADAPTER_INFO) };
    std::vector<IP_ADAPTER_INFO> adapters;
    DWORD result{ ERROR_BUFFER_OVERFLOW };

    for (int attempt = 0; attempt < 3 && result == ERROR_BUFFER_OVERFLOW; attempt++)
    {
        adapters.resize(bufferSize / sizeof(IP_ADAPTER_INFO) + 1);
        bufferSize = static_cast<ULONG>(adapters.size() * sizeof(IP_ADAPTER_INFO));
        result = GetAdaptersInfo(adapters.data(), &bufferSize);
    }

    if (result != ERROR_SUCCESS) {
        Logger::error("Failed to get network adapter info, error code " + std::to_string(result));
        return;
    }

    for (const IP_ADAPTER_INFO* adapter = adapters.data(); adapter; adapter = adapter->Next) {
        std::ostringstream mac;
        mac << std::hex << std::uppercase << std::setfill('0');
        for (UINT i = 0; i < adapter->AddressLength; i++) {
            if (i != 0) mac << "-";
            mac << std::setw(2) << static_cast<int>(adapter->Address[i]);
        }

        Logger::info("MAC Address: " + mac.str());
    }

}
