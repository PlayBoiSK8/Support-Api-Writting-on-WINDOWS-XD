#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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
    system("pause");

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

struct ProcessInfo
{
    DWORD pid = 0;
    DWORD ppid = 0;
    DWORD threads = 0;
    LONG basePrio = 0;
    std::wstring nameExe;
};

bool IsSame(const std::wstring& a, const wchar_t* b)
{
    return ::_wcsicmp(a.c_str(), b) == 0;
}

bool IsInList(const std::wstring& name, const std::vector<const wchar_t*>& list)
{
    for (const wchar_t* item : list)
    {
        if (IsSame(name, item))
        {
            return true;
        }
    }
    return false;
}

bool SnapshotProcess(std::unordered_map<DWORD, ProcessInfo>& outProcess)
{
    SmartHandle hHelpTool(::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!hHelpTool)
    {
        WhatSysSay(L"CreateToolhelp32Snapshot hHelpTool");
        return false;
    }
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(PROCESSENTRY32W);
    if (!::Process32FirstW(hHelpTool.Get(), &pe))
    {
        WhatSysSay(L"Process32First");
        return false;
    }

    do
    {
        ProcessInfo info;
        info.pid = pe.th32ProcessID;
        info.ppid = pe.th32ParentProcessID;
        info.threads = pe.cntThreads;
        info.basePrio = pe.pcPriClassBase;
        info.nameExe = pe.szExeFile;

        outProcess[info.pid] = std::move(info);
    } while (::Process32NextW(hHelpTool.Get(), &pe));

    DWORD getCheckLast = ::GetLastError();
    if (getCheckLast != ERROR_NO_MORE_FILES)
    {
        WhatSysSay(L"getCheckLast");
        return false;
    }

    return true;
}



void Print(
    DWORD pid,
    const std::unordered_map<DWORD, ProcessInfo>& procMap,
    const std::unordered_map<DWORD, std::vector<DWORD>>& childMap,
    std::unordered_set<DWORD>& visted,
    const std::wstring& nameParent,
    int depth)
{
    if (visted.count(pid) > 0)
        return;
    visted.insert(pid);

    auto it = procMap.find(pid);
    if (it == procMap.end())
        return;

    const ProcessInfo& p = it->second;
    if (depth == 0)
    {
        std::wcout << L"\n\nParent : " << p.nameExe.c_str()
            << L" PID : " << p.pid ;
    }
    else
    {
        std::wstring indent(depth * 4, L' ');
        std::wcout << L"\n"
            << indent << L"- Child : " << p.nameExe.c_str()
            << L" PID : " << p.pid << L" PPID : " << p.ppid;
    }


    auto child = childMap.find(pid);
    if (child == childMap.end())
        return;

    for (DWORD childPid : child->second)
    {
        Print(childPid, procMap, childMap, visted, p.nameExe, depth + 1);
    }
}



int wmain(int argc, wchar_t* argv[])
{
    std::unordered_map<DWORD, ProcessInfo> procMap;
    if (!SnapshotProcess(procMap))
        return 1;

    std::unordered_map<DWORD, std::vector<DWORD>> childMap;
    std::vector<DWORD> roots;

    for (const auto& kv : procMap)
    {
        const ProcessInfo& p = kv.second;
        if (p.ppid != p.pid && procMap.count(p.ppid) > 0)
            childMap[p.ppid].push_back(p.pid);
        else
            roots.push_back(p.pid);
    }

    std::sort(roots.begin(), roots.end());
    for (auto& kv : childMap)
        std::sort(kv.second.begin(), kv.second.end());

    std::unordered_set<DWORD> visited;

    if (argc >= 2)
    {

        wchar_t* endPtr = nullptr;
        DWORD filterPid = std::wcstoul(argv[1], &endPtr, 10);
        bool isNumeric = (*argv[1] != L'\0' && *endPtr == L'\0');

        if (isNumeric)
        {
            if (procMap.count(filterPid) > 0)
            {
                Print(filterPid, procMap, childMap, visited, L"", 0);
            }
            else
                std::wcout << L"\nSorry dude, not found XDD for " << filterPid;
        }
        else
        {
            bool foundAny = false;
            for (const auto& kv : procMap)
            {
                if (IsSame(kv.second.nameExe, argv[1]))
                {
                    foundAny = true;
                    Print(kv.first, procMap, childMap, visited, L"", 0);
                }
            }
            if (!foundAny)
            {
                std::wcout << L"\nSorry dude, not found XDD for " << argv[1];
            }
        }
    }
    else
    {
        for (DWORD rootPid : roots)
            Print(rootPid, procMap, childMap, visited, L"", 0);
    }

    std::wcout << L"\n\n";
    system("pause");
    return 0;
}