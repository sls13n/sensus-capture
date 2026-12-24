#pragma once

#include <windows.h>
#include "Catalog.h"

namespace Capture {

// Both executables live in <package>\app. Keep the one removable set below
// <package>\data so deleting a set never touches settings or executables.
struct LocalPaths {
    WCHAR data[MAX_PATH];
    WCHAR folder[MAX_PATH];
    WCHAR pattern[MAX_PATH];
    WCHAR manifest[MAX_PATH];

    bool init(const WCHAR *appDir) {
        if (!appDir || *appDir != L'\\' || wcslen(appDir) >= MAX_PATH ||
            wcspbrk(appDir, L":*?\"<>|/") || wcsstr(appDir, L"\\.") ||
            wcsstr(appDir, L"\\\\")) return false;
        const WCHAR *volume = wcschr(appDir + 1, L'\\');
        const WCHAR *last = wcsrchr(appDir, L'\\');
        if (!volume || last == volume || lstrcmpiW(last, L"\\app")) return false;

        const size_t base = last - appDir;
        // Reserve room for a separator, the longest managed leaf, and NUL.
        if (base + wcslen(L"\\data\\capture") + 1 + MaxLeaf > MAX_PATH) return false;
        wcsncpy_s(data, MAX_PATH, appDir, base);
        wcscat_s(data, MAX_PATH, L"\\data");
        wsprintfW(folder, L"%s\\capture", data);
        wsprintfW(pattern, L"%s\\*", folder);
        wsprintfW(manifest, L"%s\\%s", folder, Manifest);
        return true;
    }
};

} // namespace Capture
