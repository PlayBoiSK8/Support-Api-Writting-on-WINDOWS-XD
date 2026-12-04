#define NOMINMAX
#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>
#include <psapi.h>
#include <iostream>


class SmartHandle
{
public:
    explicit SmartHandle(HANDLE h = INVALID_HANDLE_VALUE) noexcept : m_handle(h) {}
    ~SmartHandle() noexcept { Close(); }
    SmartHandle(const SmartHandle&) = delete;
    SmartHandle& operator=(const SmartHandle&) = delete;
    SmartHandle(SmartHandle&& other) noexcept : m_handle(other.m_handle)
    {
        other.m_handle = INVALID_HANDLE_VALUE;
    }
    SmartHandle& operator=(SmartHandle&& other) noexcept
    {
        if (this != &other)
        {
            Close();
            m_handle = other.m_handle;
            other.m_handle = INVALID_HANDLE_VALUE;
        }
        return *this;
    }

    [[nodiscard]] HANDLE Get() const noexcept
    {
        return m_handle;
    }

    HANDLE* GetAddressOf() noexcept
    {
        Close();
        return &m_handle;
    }

    [[nodiscard]] bool IsValid() noexcept
    {
        return m_handle != NULL && m_handle != INVALID_HANDLE_VALUE;
    }

    explicit operator bool() noexcept
    {
        return IsValid();
    }

    HANDLE Detach() noexcept
    {
        HANDLE temp = m_handle;
        m_handle = INVALID_HANDLE_VALUE;
        return temp;
    }

    void Attach(HANDLE h) noexcept
    {
        Close();
        m_handle = h;
    }

    void Close() noexcept
    {
        if (IsValid())
        {
            ::CloseHandle(m_handle);
            m_handle = INVALID_HANDLE_VALUE;
        }
    }

private:
    HANDLE m_handle;
};

void WhatSysSay(LPCWSTR apiContext)
{
    DWORD getCodeError = ::GetLastError();
    LPWSTR saveLog = nullptr;

    DWORD afterFormat = ::FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        getCodeError,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPWSTR>(&saveLog),
        0,
        nullptr);

    std::wcerr << L"\nWe have problem at " << apiContext;
    std::wcerr << L"\nError code decimal is " << getCodeError;
    std::wcerr << L"\nError code heximal is " << std::hex << getCodeError << std::dec;

    if (afterFormat > 0 && saveLog != nullptr)
    {
        std::wcerr << L"\nAnd System say : " << saveLog;
    }
    else
    {
        std::wcerr << L"\nSorry dude but system dont know what happen ! :D ";
    }

    if (saveLog != nullptr)
    {
        ::LocalFree(saveLog);
    }
}

struct ScanMatch
{
    uintptr_t RemoteAddress;
    DWORD RegionType;
    DWORD RegionProtect;
};

struct ScanStatus
{
    size_t RegionVisited = 0;
    size_t rpmSuccess = 0;
    size_t rpmFails = 0;
    size_t BytesReaded = 0;
};

std::vector<int> ParsePattern(std::string PatternStrings)
{
    std::vector<int> pattern;
    std::istringstream iss(PatternStrings);
    std::string token;

    while (iss >> token)
    {
        if (token == "?" || token == "??")
        {
            pattern.push_back(-1);
        }
        else
        {
            unsigned long value = std::strtoull(token.c_str(), nullptr, 16);
            pattern.push_back(static_cast<int>(value & 0xFF));
        }
    }
    return pattern;
}

void ScanLocalBuffer(
    const uint8_t* LocalBuffer,
    size_t ValidBytes,
    uintptr_t BaseAddressChunk,
    std::vector<int>& pattern,
    DWORD RegionType,
    DWORD RegionProtect,
    std::vector<ScanMatch>& outMatch)
{
    const size_t patternLen = pattern.size();
    if (patternLen == 0 || ValidBytes < patternLen)
    {
        return;
    }
    const size_t maxBytes = ValidBytes - patternLen;
    const int firstByte = pattern[0];
    const int* patternData = pattern.data();

    for (size_t i = 0; i <= maxBytes; i++)
    {
        if (firstByte != -1 && LocalBuffer[i] != static_cast<uint8_t>(firstByte))
        {
            continue;
        }

        bool matched = true;
        for (size_t j = 1; j < patternLen; j++)
        {
            if (patternData[j] != -1 && LocalBuffer[i + j] != static_cast<uint8_t>(patternData[j]))
            {
                matched = false;
                break;
            }
        }
        if (matched)
        {
            outMatch.push_back({ BaseAddressChunk + i,
                                RegionType,
                                RegionProtect });
        }
    }
}

bool IsRead(DWORD RegionProtect)
{
    if ((RegionProtect & PAGE_GUARD) != 0)
    {
        return false;
    }

    DWORD base = RegionProtect & 0xFF;
    return base == PAGE_EXECUTE_READ ||
        base == PAGE_EXECUTE_READWRITE ||
        base == PAGE_EXECUTE_WRITECOPY;
}

std::vector<ScanMatch> ScanRemoteAccess(
    HANDLE hProcess,
    const std::string& Pattern,
    ScanStatus& scanSt)
{
    std::vector<ScanMatch> matches;
    std::vector<int> pattern = ParsePattern(Pattern);
    const size_t patternLen = pattern.size();
    if (patternLen == 0)
    {
        return matches;
    }

    constexpr size_t define1mb = 1024 * 1024;
    const size_t chunkSize = std::max(define1mb, patternLen);
    const size_t overlap = (patternLen > 1) ? patternLen - 1 : 0;
    std::vector<uint8_t> localBuffer(chunkSize);

    SYSTEM_INFO sysInfo;
    ::GetSystemInfo(&sysInfo);

    auto currentAddr = static_cast<const uint8_t*>(sysInfo.lpMinimumApplicationAddress);
    const auto maxAddr = static_cast<const uint8_t*>(sysInfo.lpMaximumApplicationAddress);

    MEMORY_BASIC_INFORMATION mbi{};

    while (currentAddr < maxAddr)
    {
        if (::VirtualQueryEx(hProcess, currentAddr, &mbi, sizeof(mbi)) == 0)
        {
            break;
        }

        if (mbi.State == MEM_COMMIT && IsRead(mbi.Protect))
        {
            scanSt.RegionVisited++;
            size_t regionOffset = 0;
            const auto regionBase = static_cast<const uint8_t*>(mbi.BaseAddress);
            while (regionOffset < mbi.RegionSize)
            {
                const size_t remaining = mbi.RegionSize - regionOffset;
                const size_t toRead = std::min(remaining, chunkSize);
                LPCVOID remoteChunkAddress = regionBase + regionOffset;
                size_t bytesRead = 0;
                scanSt.rpmSuccess++;

                bool oke = ::ReadProcessMemory(hProcess, remoteChunkAddress, localBuffer.data(), toRead, &bytesRead);
                if (!oke && bytesRead == 0)
                {
                    scanSt.rpmFails++;
                }

                if (bytesRead >= patternLen)
                {
                    scanSt.BytesReaded += bytesRead;
                    ScanLocalBuffer(localBuffer.data(),
                        bytesRead,
                        reinterpret_cast<uintptr_t>(remoteChunkAddress),
                        pattern,
                        mbi.Type,
                        mbi.Protect,
                        matches);
                }

                if (regionOffset + toRead >= mbi.RegionSize)
                {
                    break;
                }
                regionOffset += (toRead - overlap);
            }
        }
        const auto nextAddr = static_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
        if (nextAddr <= currentAddr)
        {
            break;
        }
        currentAddr = nextAddr;
    }
    return matches;
}

void PrintRemoteMatch(HANDLE hProcess, const ScanMatch& m)
{
    const char* perm = ((m.RegionProtect & 0xFF) == PAGE_EXECUTE_READWRITE) ? "RWX" : "R-X";

    WCHAR modPath[MAX_PATH]{};
    if (::GetMappedFileNameW(hProcess, reinterpret_cast<LPVOID>(m.RemoteAddress), modPath, MAX_PATH) > 0)
    {
        const WCHAR* shortName = std::wcsrchr(modPath, L'\\');
        std::printf("  [+] 0x%016llX | %s | Module: %ls\n",
            static_cast<unsigned long long>(m.RemoteAddress),
            perm,
            shortName ? (shortName + 1) : modPath);
    }
    else
    {
        // Vùng có quyền thực thi nhưng không có file .exe/.dll hậu thuẫn!
        std::printf("  [!] 0x%016llX | %s | UNBACKED PRIVATE MEMORY (Synthetic / JIT / Injection)\n",
            static_cast<unsigned long long>(m.RemoteAddress),
            perm);
    }
}

int main(int argc, char* argv[])
{
    if (argc < 3)
    {
        std::printf("Usage: %s <PID> \"<AOB Pattern>\"\n", argv[0]);
        std::printf("Example: %s 12345 \"48 8B 05 ?? ?? ?? ?? C3\"\n", argv[0]);
        return 1;
    }
    const DWORD targetPid = std::strtoul(argv[1], nullptr, 10);
    const std::string patternStr = argv[2];

    SmartHandle hProcess(::OpenProcess(
        PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
        FALSE,
        targetPid));

    if (!hProcess)
    {
        WhatSysSay(L"SmartHandle hProcess");
        return 1;
    }

    ScanStatus stats{};
    std::vector<ScanMatch> matches = ScanRemoteAccess(hProcess.Get(), patternStr, stats);

    std::printf("[*] Stats: Regions=%zu | ReadProcessMemory calls=%zu | Failed=%zu | Read=%.2f MB \n",
        stats.RegionVisited,
        stats.rpmSuccess,
        stats.rpmFails,
        static_cast<double>(stats.BytesReaded) / (1024.0 * 1024.0));
    std::printf("[+] Found %zu matches: \n\n", matches.size());

    for (size_t i = 0; i < matches.size() && i < 50; ++i)
    {
        PrintRemoteMatch(hProcess.Get(), matches[i]);
    }
    system("pause");
}
