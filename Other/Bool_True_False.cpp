
// Check Protect Mode if it Execute 
bool IsPageExecutable(DWORD protect) {
    if ((protect & PAGE_GUARD) != 0) {
        return false;
    }
    const DWORD base = protect & 0xFF;
    return base == PAGE_EXECUTE ||
        base == PAGE_EXECUTE_READ ||
        base == PAGE_EXECUTE_READWRITE ||
        base == PAGE_EXECUTE_WRITECOPY;
}
