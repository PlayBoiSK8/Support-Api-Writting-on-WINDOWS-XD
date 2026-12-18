int wmain(int argc, wchar_t* argv[])
{
    if (argc >= 2)
    {

        wchar_t* endPtr = nullptr;
        DWORD filterPid = std::wcstoul(argv[1], &endPtr, 10);
        bool isNumeric = (*argv[1] != L'\0' && *endPtr == L'\0');

        if (isNumeric)
        {
            //if(...filterPid...)
        }
        else //input is wchar_t
        {
            //if(...argv[1]...)
        }

}