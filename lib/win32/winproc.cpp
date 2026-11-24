// --------------------------------------------------------
// Program path using network connection port (PFNC)
// License: MIT
//
// Copyright (C) 2024 Anders Lövgren, Xertified AB.
// --------------------------------------------------------

#include <windows.h>
#include <string>
#include <vector>

#include "process.hpp"
#include "error.hpp"

//
// Always use the wide character (W) version of the Windows API so that paths
// containing non-ASCII characters (i.e. Chinese or Hindi) are preserved. The
// path is converted to UTF-8 when returned from Process::get_filepath().
//
// The path is left empty when the process can't be opened. There is no second
// lookup by program name: a name found on the PATH says nothing about which
// program that owns the connection.
//

void Process::set_path(int pid)
{
    ErrorLogger error(false);

    HANDLE processHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!processHandle)
    {
        error.suppress();
        error.write("Failed open process", pid);
        error.restore();
        return;
    }

    //
    // Use buffer large enough for extended-length paths (not limited to MAX_PATH).
    //
    std::vector<wchar_t> buffer(32768);
    DWORD size = static_cast<DWORD>(buffer.size());

    if (QueryFullProcessImageNameW(processHandle, 0, buffer.data(), &size))
    {
        path.assign(std::wstring(buffer.data(), size));
    }
    else
    {
        error.write("Failed to get process image name");
    }

    CloseHandle(processHandle);
}
