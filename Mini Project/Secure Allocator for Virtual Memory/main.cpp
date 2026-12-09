#include <windows.h>
#include <iostream>
#include <stdint.h>
#include <cstring>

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

void WhatSysSaySehError(DWORD errorCode)
{
    LPWSTR saveLog = nullptr;
    HMODULE hNtDll = ::GetModuleHandleW(L"ntdll.dll");
    DWORD afterFormat = ::FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_HMODULE |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        hNtDll,
        errorCode,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast <LPWSTR> (&saveLog),
        0,
        nullptr
    );

    std::wcerr << L"\n\nYour code SEH is 0x" << std::hex << errorCode;

    if (afterFormat > 0 && saveLog != nullptr) {
        std::wcerr << L"\nAnd System say : " << saveLog;
        ::LocalFree(saveLog);
    }
    else {
        std::wcerr << L"\nSorry dude but system dont know what happen ! :D ";
    }
}


size_t PageAllocate(size_t SizeRequire, size_t PageSize)
{
    if (SizeRequire == 0)
    {
        return PageSize;
    }

    if (SizeRequire > (MAXSIZE_T - PageSize))
    {
        return 0;
    }
    return (SizeRequire + PageSize - 1) & ~(PageSize - 1);
}

class SecBuffer
{
public:
    explicit SecBuffer(size_t requestSize)
    {
        SYSTEM_INFO st{};
        ::GetSystemInfo(&st);
        const size_t pageSize = st.dwPageSize;
        const size_t aligned = PageAllocate(requestSize, pageSize);
        if (aligned == 0)
        {
            std::printf("[!] SecureBuffer: Requested size overflow!\n");
            return;
        }
        LPVOID mem = ::VirtualAlloc(nullptr, aligned, MEM_COMMIT, PAGE_READWRITE);
        if (mem == nullptr)
        {
            WhatSysSay(L"VirtualAlloc mem");
            return;
        }
        _ptr = mem;
        _requestedSize = requestSize;
        _alignedSize = aligned;

        if (::VirtualLock(mem, aligned))
        {
            _isLocked = true;
        }
        else
        {
            WhatSysSay(L"VirtualLock");
            return;
        }
    }

    ~SecBuffer() { Destroy(); }
    SecBuffer(const SecBuffer&) = delete;
    SecBuffer& operator=(const SecBuffer&) = delete;

    bool IsValid() const
    {
        return _ptr != nullptr;
    }
    bool IsLocked() const
    {
        return _isLocked;
    }
    size_t Size() const
    {
        return _requestedSize;
    }
    size_t AlignedSize() const
    {
        return _alignedSize;
    }
    uint8_t* Data()
    {
        return static_cast<uint8_t*>(_ptr);
    }
    const uint8_t* Data() const
    {
        return static_cast<uint8_t*>(_ptr);
    }
    bool SetReadWrite() { return ChangeProtection(PAGE_READWRITE); }
    bool SetReadOnly() { return ChangeProtection(PAGE_READONLY); }
    bool SetNoAccess() { return ChangeProtection(PAGE_NOACCESS); }

    void Destroy()
    {
        if (_ptr == nullptr)
        {
            return;
        }
        DWORD oldProtect = 0;
        if (!::VirtualProtect(_ptr, _alignedSize, PAGE_READWRITE, &oldProtect))
        {
            WhatSysSay(L"VirtualProtect at void Destroy");
            return;
        }

        __try {
            ::SecureZeroMemory(_ptr, _alignedSize);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {
            DWORD exceptionCode = GetExceptionCode(); // e.g., 0xC0000005 (Access Violation)
            WhatSysSaySehError(exceptionCode);
            return;
        }


        if (_isLocked)
        {
            ::VirtualUnlock(_ptr, _alignedSize);
            _isLocked = false;
        }
        if (::VirtualFree(_ptr, 0, MEM_RELEASE)==0)
        {
            WhatSysSay(L"VirtualFree ");
            return;
        }

        _ptr = nullptr;
        _requestedSize = 0;
        _alignedSize = 0;
    }

private:
    bool ChangeProtection(DWORD newProtect)
    {
        if (_ptr == nullptr)
        {
            return false;
        }
        DWORD oldProtect = 0;
        if (!::VirtualProtect(_ptr, _alignedSize, newProtect, &oldProtect))
        {
            WhatSysSay(L"VirtualProtect at bool ChangeProtection");
        }
        return true;
    }

    LPVOID _ptr = nullptr;
    size_t _requestedSize = 0;
    size_t _alignedSize = 0;
    bool _isLocked = false;
};


/* example use ;D  
int main()
{
    {
        SecBuffer tryTest(5000);
        if (!tryTest.IsValid())
        {
            return 1;
        }

        const char *testInput = "GianCoDangIuKhongUwU?";
        std::memcpy(tryTest.Data(), testInput, std::strlen(testInput) + 1);

        if (tryTest.SetReadOnly())
        {
            std::wcout << L"\nThe data testInput is " << reinterpret_cast<const char *>(tryTest.Data());
        }
    }

    
    std::wcout << L"\n\n";
    system("pause");
}
*/