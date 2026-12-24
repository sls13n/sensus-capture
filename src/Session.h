#pragma once

#include <windows.h>
#include <storemgr.h>
#include "LocalPaths.h"

namespace Capture {

enum Action { Idle, Acquire, Export, Erase };

// The shell can close the view when another app is selected. The worker keeps
// this mapping alive so a new view can reattach to an operation in progress.
struct State {
    DWORD pid;
    Action action;
    volatile bool cancelled;
    int progress; // 0..1000, or -1 for no bar
    WCHAR usb[16];
    WCHAR message[128];
};

class Session {
public:
    Session() : mapping(NULL), mutex(NULL), state(NULL) {}
    ~Session() {
        if (state) UnmapViewOfFile(state);
        if (mapping) CloseHandle(mapping);
        if (mutex) CloseHandle(mutex);
    }

    bool open() {
        mutex = CreateMutexW(NULL, FALSE, L"SensusCapture.Lock.1");
        mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE,
                                     0, sizeof(State), L"SensusCapture.Data.1");
        if (mapping)
            state = static_cast<State*>(MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, sizeof(State)));
        return mutex && state;
    }
    bool lock(DWORD timeout = INFINITE) {
        DWORD rc = WaitForSingleObject(mutex, timeout);
        return rc == WAIT_OBJECT_0 || rc == WAIT_ABANDONED;
    }
    void unlock() { ReleaseMutex(mutex); }
    State *data() const { return state; }

private:
    Session(const Session&);
    Session& operator=(const Session&);
    HANDLE mapping;
    HANDLE mutex;
    State *state;
};

inline bool mounted(const WCHAR *root, CE_VOLUME_INFO &volume) {
    ZeroMemory(&volume, sizeof(volume));
    volume.cbSize = sizeof(volume);
    return CeGetVolumeInfoW(root, CeVolumeInfoLevelStandard, &volume)
        && (volume.dwFlags & CE_VOLUME_FLAG_STORE) && *volume.szStoreName
        && lstrcmpiW(volume.szStoreName, L"DSK0:") != 0;
}

inline bool usbName(const WCHAR *name) {
    if (name[0] != L'U' || name[1] != L'H' || !name[2] || wcslen(name) > 10)
        return false;
    for (const WCHAR *p = name + 2; *p; ++p)
        if (*p < L'0' || *p > L'9') return false;
    return true;
}

inline bool findUsb(WCHAR *root) {
    root[0] = 0;
    WIN32_FIND_DATAW entry;
    HANDLE search = FindFirstFileW(L"\\UH*", &entry);
    if (search == INVALID_HANDLE_VALUE) return false;
    do {
        if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !usbName(entry.cFileName))
            continue;
        WCHAR candidate[16];
        wsprintfW(candidate, L"\\%s\\", entry.cFileName);
        CE_VOLUME_INFO volume;
        if (mounted(candidate, volume) && (!*root || lstrcmpiW(candidate, root) < 0))
            wcscpy_s(root, 16, candidate);
    } while (FindNextFileW(search, &entry));
    FindClose(search);
    return *root != 0;
}

inline bool hasFiles(const LocalPaths &paths) {
    WIN32_FIND_DATAW entry;
    HANDLE search = FindFirstFileW(paths.pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && managedFile(entry.cFileName)) {
            found = true;
            break;
        }
    } while (FindNextFileW(search, &entry));
    FindClose(search);
    return found;
}

} // namespace Capture
