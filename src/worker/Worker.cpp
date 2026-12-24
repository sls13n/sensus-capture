#include "Job.h"
#include "Ihu30.h"
#include "Export.h"

namespace Capture {

Job job;

// Only acquisition and the expected file layout vary by IHU revision.
// Copy and Delete work on the same local folder regardless of the reader.
struct Backend {
    ULONGLONG bytes;
    bool (*supported)(const Paths &);
    bool (*acquire)(const Paths &);
    bool (*complete)(const Catalog &);
};

static const Backend backends[] = {
    { Ihu30::totalBytes, Ihu30::supported, Ihu30::acquire, Ihu30::complete }
};

struct LocalSet {
    WCHAR files[MaxFiles][MaxLeaf];
    unsigned count;
    ULONGLONG bytes;

    bool scan(const LocalPaths &paths) {
        count = 0;
        bytes = 0;
        WIN32_FIND_DATAW entry;
        HANDLE search = FindFirstFileW(paths.pattern, &entry);
        if (search == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ||
                   error == ERROR_NO_MORE_FILES;
        }
        bool ok = true;
        do {
            if (!wcscmp(entry.cFileName, L".") || !wcscmp(entry.cFileName, L"..")) continue;
            if (count == MaxFiles || (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                !managedFile(entry.cFileName)) {
                ok = false;
                break;
            }
            wcscpy_s(files[count++], MaxLeaf, entry.cFileName);
            bytes += (ULONGLONG(entry.nFileSizeHigh) << 32) + entry.nFileSizeLow;
        } while (FindNextFileW(search, &entry));
        if (GetLastError() != ERROR_NO_MORE_FILES) ok = false;
        FindClose(search);
        return ok;
    }

    bool erase(const LocalPaths &paths, bool replacing) {
        if (!count) return true;
        const WCHAR *label = replacing ? L"Removing previous capture" : L"Deleting capture";
        job.update(label, 0);
        // Keep short operations visible for at least one display refresh.
        Sleep(250);
        for (unsigned i = 0; i < count; ++i) {
            if (replacing && job.cancelled()) return false;
            WCHAR path[MAX_PATH];
            wsprintfW(path, L"%s\\%s", paths.folder, files[i]);
            if (!DeleteFileW(path)) return job.fail(L"Could not delete capture");
            job.update(label, (i + 1) * 1000 / (count + 1));
            // Let even a fast file system show intermediate delete progress.
            if (!replacing) Sleep(600 / count);
        }
        if (!RemoveDirectoryW(paths.folder)) return job.fail(L"Could not remove capture folder");
        return true;
    }
};

static bool execute(Action action, const WCHAR *usb) {
    Paths paths;
    LocalPaths storage;
    if (!paths.init() || !storage.init(paths.app) ||
        !paths.set(storage.folder) || !paths.checkVolume())
        return job.fail(L"App storage unavailable");
    if (action == Acquire && GetFileAttributesW(storage.data) == INVALID_FILE_ATTRIBUTES &&
        !CreateDirectoryW(storage.data, NULL))
        return job.fail(L"Could not create app data folder");
    LocalSet local;
    if (!local.scan(storage)) return job.fail(L"Check the capture folder");
    if (action == Export) {
        static UsbExport usbCopy;
        if (usbCopy.readInventory(storage, local.count, local.bytes)) {
            for (unsigned i = 0; i < _countof(backends); ++i)
                if (backends[i].complete(usbCopy.catalog)) return usbCopy.run(usb, storage);
        }
        return job.fail(L"Incomplete capture. Run Capture again");
    }
    if (action == Erase) {
        if (!local.erase(storage, false)) return false;
        job.update(L"Delete finished", 1000);
        return true;
    }
    if (action == Acquire) {
        for (unsigned i = 0; i < _countof(backends); ++i) {
            const Backend &backend = backends[i];
            if (!backend.supported(paths)) continue;
            const ULONGLONG required = backend.bytes + 2 * MiB;
            if (local.bytes < required && !freeSpace(storage.data, required - local.bytes))
                return job.fail(L"Insufficient space in app storage");
            if (!local.erase(storage, true) || job.cancelled()) return false;
            return backend.acquire(paths);
        }
        return false; // The detector set a specific error before any deletion.
    }
    return job.fail(L"Unknown operation");
}

} // namespace Capture

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    using namespace Capture;
    Session &session = job.channel;
    if (!session.open() || !session.lock()) return 1;
    State current = *session.data();
    session.unlock();
    if (current.pid != GetCurrentProcessId() || current.action == Idle) return 1;
    initCRC();
    bool success = execute(current.action, current.usb);
    job.finish();
    return success ? 0 : 2;
}
