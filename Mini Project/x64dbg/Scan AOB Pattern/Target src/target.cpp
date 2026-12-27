#include <windows.h>
#include <vector>
#include <iostream>
#include <cstring>
#include <sstream>
#include <psapi.h>

class SmartVirtualMemory
{
public:
    explicit SmartVirtualMemory(LPVOID baseAddress = nullptr) noexcept : m_baseAddress(baseAddress) {}
    ~SmartVirtualMemory() noexcept { Release(); }
    SmartVirtualMemory(const SmartVirtualMemory &) = delete;
    SmartVirtualMemory &operator=(const SmartVirtualMemory &) = delete;
    SmartVirtualMemory(SmartVirtualMemory &&other) noexcept : m_baseAddress(other.m_baseAddress)
    {
        other.m_baseAddress = nullptr;
    }

    SmartVirtualMemory &operator=(SmartVirtualMemory &&other) noexcept
    {
        if (this != &other)
        {
            Release();
            m_baseAddress = other.m_baseAddress;
            other.m_baseAddress = nullptr;
        }
        return *this;
    }

    [[nodiscard]] LPVOID Get() noexcept
    {
        return m_baseAddress;
    }

    BYTE *AsByte() noexcept
    {
        return static_cast<BYTE *>(m_baseAddress);
    }

    [[nodiscard]] bool IsValid() const noexcept
    {
        return m_baseAddress != nullptr;
    }

    explicit operator bool() noexcept
    {
        return IsValid();
    }

    void Release() noexcept
    {
        if (IsValid())
        {
            ::VirtualFree(m_baseAddress, 0, MEM_RELEASE);
            m_baseAddress = nullptr;
        }
    }

private:
    LPVOID m_baseAddress;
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


int main()
{
    SYSTEM_INFO st = {};
    ::GetSystemInfo(&st);

    SmartVirtualMemory testPage(::VirtualAlloc(nullptr, st.dwPageSize, MEM_COMMIT, PAGE_READWRITE));
    if (!testPage)
    {
        WhatSysSay(L"SmartVirtualMemory testPage");
    }

    const BYTE data[] = {0x48, 0x8B, 0x05, 0x11, 0x22, 0x33, 0x44, 0xC3};
    std::memcpy(testPage.Get(), data, sizeof(data));

    LPVOID changeAccess = ::VirtualAlloc(testPage.Get(), st.dwPageSize, MEM_COMMIT, PAGE_EXECUTE_READ);
    if (!changeAccess)
    {
        WhatSysSay(L"changeAccess");
    }

   

    std::cout << "\n\n";
    system("pause");
}