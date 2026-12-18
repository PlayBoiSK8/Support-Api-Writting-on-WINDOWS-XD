
//example in main(): 
//std::wstring getSelf = GetSelfPath();


std::wstring GetSelfPath()
{
    std::wstring path(MAX_PATH, L'\0');
    while (true)
    {
        DWORD len = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (len == 0)
        {
            return path = {};
        }
        if (len < MAX_PATH - 1)
        {
            path.resize(len);
            return path;
        }
        path.resize(path.size() * 2);
    }
};