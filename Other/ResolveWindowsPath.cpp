std::wstring ResolveWindowsPowerShellPath() {
    wchar_t winDir[MAX_PATH]{};
    UINT len = ::GetWindowsDirectoryW(winDir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return L"app.exe";
    }

    BOOL isWow64 = FALSE;
    ::IsWow64Process(::GetCurrentProcess(), &isWow64);

    std::wstring path = winDir;
    path += isWow64 ? L"\\Sysnative\\...\\app.exe"
        : L"\\System32\\...\\app.exe";
    return path;
}


int main()
{
	std::wstring psPath = ResolveWindowsPowerShellPath();

            std::wstring cmdLine = L"\"" + psPath + L"\" -NoExit";
            std::vector<wchar_t> cmdBuf(cmdLine.begin(), cmdLine.end());
            cmdBuf.push_back(L'\0');

            LPCWSTR appName = (psPath == L"app.exe") ? nullptr : psPath.c_str();
			
			//use LPCWSTR =  appName / psPath.c_str()
			//use LPWSTR = cmdBuf.data()
}