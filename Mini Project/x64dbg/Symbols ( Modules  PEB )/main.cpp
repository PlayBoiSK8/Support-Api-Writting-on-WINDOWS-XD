#include <windows.h>
#include <psapi.h>
#include <iostream>
#include <vector>
#include <algorithm>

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

struct ModuleRecord
{
    std::wstring baseName;
    DWORD sizeImage;
    uintptr_t baseAddress;
    uintptr_t endAddress;
    uintptr_t entryPoint;
};

bool CompareByBaseAddress(const ModuleRecord& a, const ModuleRecord& b)
{
    return a.baseAddress < b.baseAddress;
}

bool EnumAllModule(HANDLE hProc, std::vector<ModuleRecord>& outModules)
{
    std::vector<HMODULE> hModule;
    DWORD cb = 0;
    DWORD byteNeed = 256 * sizeof(HMODULE);

    do
    {
        hModule.resize(byteNeed / sizeof(HMODULE) + 32);
        cb = static_cast<DWORD>(hModule.size() * sizeof(HMODULE));
        if (!::EnumProcessModulesEx(hProc, hModule.data(), cb, &byteNeed, LIST_MODULES_ALL))
        {
            WhatSysSay(L"EnumProcessModules");
            return false;
        }
    } while (byteNeed > cb);
    hModule.resize(byteNeed / sizeof(HMODULE));
    outModules.clear();
    outModules.reserve(hModule.size());

    for (HMODULE mov : hModule)
    {
        MODULEINFO mi{};
        if (!::GetModuleInformation(hProc, mov, &mi, sizeof(MODULEINFO)))
            continue;

        WCHAR outString[MAX_PATH]{};
        DWORD tryGetBaseName = ::GetModuleBaseNameW(hProc, mov, outString, MAX_PATH);

        ModuleRecord movi{};
        movi.baseName = (tryGetBaseName > 0) ? std::wstring(outString, tryGetBaseName) : L"Unknow";
        movi.sizeImage = mi.SizeOfImage;
        movi.baseAddress = reinterpret_cast<uintptr_t>(mi.lpBaseOfDll);
        movi.endAddress = movi.sizeImage + movi.baseAddress;
        movi.entryPoint = reinterpret_cast<uintptr_t>(mi.EntryPoint);
        outModules.push_back(std::move(movi));
    }
    std::sort(outModules.begin(), outModules.end(), CompareByBaseAddress);
    return true;
}

int wmain(int argc, wchar_t* argv[])
{
    DWORD filterPid = (argc < 2) ? ::GetCurrentProcessId() : std::wcstoul(argv[1], nullptr, 10);

    SmartHandle openPidTarget(::OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, filterPid));
    if (!openPidTarget)
    {
        WhatSysSay(L"SmartHandle openPidTarget");
        return 1;
    }

    std::vector<ModuleRecord> dataBaseModule;
    if (!EnumAllModule(openPidTarget.Get(), dataBaseModule))
        return 1;

    std::wprintf(L"[+] Loaded Modules Found: %zu\n\n", dataBaseModule.size());
    std::wprintf(L" %-18s | %-18s | %-11s | %-18s | %ls\n",
        L"BaseAddress", L"EndAddress", L"SizeOfImage", L"EntryPoint", L"Module Base Name");
    std::wprintf(L"---------------------------------------------------------------------------------------------------\n");

    for (const ModuleRecord& mov : dataBaseModule)
    {
        std::wprintf(L" 0x%016llX | 0x%016llX | 0x%08lX  | 0x%016llX | %ls\n",
            static_cast<unsigned long long>(mov.baseAddress),
            static_cast<unsigned long long>(mov.endAddress),
            mov.sizeImage,
            static_cast<unsigned long long>(mov.entryPoint),
            mov.baseName.c_str());
    }

    system("pause");
    return 0;
}
