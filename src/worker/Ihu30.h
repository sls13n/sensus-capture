#pragma once

#include "Job.h"
#include "Ihu30Format.h"

// Use the two upstream capture routines, including their hardware checks,
// reader cleanup, double reads, CRCs and exact emmc.txt format. Keep each
// CLI entry point private to this adapter. Both use the same CE Output API.
namespace Ihu30 {

static Capture::Inventory inventory;
static ULONGLONG written;
static const ULONGLONG totalBytes = (ULONGLONG)DISK_SECTORS * 512 + norBytes;

struct Output : public ::Output {
    DWORD checksum;
    Output() : checksum(0xffffffffUL) {}

    bool write(const void *data, DWORD size) {
        if (Capture::job.cancelled() || !::Output::write(data, size)) return false;
        checksum = updateCRC(checksum, static_cast<const BYTE*>(data), size);
        if (size == BLOCK_BYTES) {
            written += size;
            if (written % (2 * Capture::MiB) == 0) {
                Capture::job.update(written <= norBytes ? L"Capturing NOR" :
                                    L"Capturing eMMC", (int)(written * 999 / totalBytes));
            }
        }
        return true;
    }

    bool publish() {
        const WCHAR *leaf = wcsrchr(name, L'\\');
        return leaf && !Capture::job.cancelled() && ::Output::publish()
            && inventory.record(leaf + 1, bytes, ~checksum);
    }
};

namespace Nor {
#include <nor-dump/src/main.cpp>
}
namespace Emmc {
#include <emmc-dump/src/main.cpp>
}

static bool supported(const Paths &paths) {
    DWORD device;
    HANDLE disk = openDisk(device);
    if (disk == INVALID_HANDLE_VALUE)
        return Capture::job.fail(L"Unsupported IHU storage");
    CloseHandle(disk);
    const WCHAR *readers[] = { L"nor-reader.dll", L"emmc-reader.dll" };
    for (int i = 0; i < 2; ++i) {
        WCHAR path[MAX_PATH];
        wsprintfW(path, L"%s\\%s", paths.app, readers[i]);
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
            return Capture::job.fail(L"Capture reader missing");
    }
    return true;
}

static bool acquire(const Paths &paths) {
    using namespace Capture;
    if (!paths.prepare(totalBytes) || !inventory.begin(paths, deviceName))
        return job.fail(L"Check app storage space and permissions");
    job.update(L"Capturing NOR", 0);
    WCHAR args[MAX_PATH];
    wsprintfW(args, L"--out \"%s\"", paths.out);
    if (Nor::WinMain(NULL, NULL, args, 0) != 0)
        return job.fail(L"NOR capture or verification failed");
    if (job.cancelled()) return false;
    job.update(L"Capturing eMMC", 1);
    wsprintfW(args, L"--parts --part-mib %d --out \"%s\"", partMiB, paths.out);
    if (Emmc::WinMain(NULL, NULL, args, 0) != 0)
        return job.fail(L"eMMC capture or verification failed");
    if (job.cancelled()) return false;
    if (written != totalBytes || !inventory.publish())
        return job.fail(L"Could not finish capture");
    job.update(L"Capture finished", 1000);
    return true;
}

} // namespace Ihu30
