std::wstring QueryMappedPath(HANDLE hProcess, LPVOID allocationBase)
{
    WCHAR buf[MAX_PATH]{};
    DWORD len = ::GetMappedFileNameW(hProcess, allocationBase, buf, MAX_PATH);
    return (len > 0) ? std::wstring(buf, len) : L"<No Mapped File Name>";
}