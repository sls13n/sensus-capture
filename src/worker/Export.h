#pragma once

#include "Job.h"

// No flash APIs are used by the USB path. Transfer ordinary files from the
// single, completed local set. Never replace a file or directory on USB.
namespace Capture {

struct UsbExport {
    Catalog catalog;
    Paths destination;
    WCHAR root[16];
    CE_VOLUME_INFO drive;
    ULONGLONG total, processed;
    int progress;
    static const DWORD chunk = 256 * 1024;
    BYTE buffer[chunk];

    bool readInventory(const LocalPaths &local, unsigned count, ULONGLONG bytes) {
        HANDLE source = CreateFileW(local.manifest, GENERIC_READ, FILE_SHARE_READ, NULL,
                                    OPEN_EXISTING, 0, NULL);
        if (source == INVALID_HANDLE_VALUE) return false;
        DWORD n = 0;
        bool ok = ReadFile(source, buffer, 8192, &n, NULL) && n > 0 && n < 8192;
        CloseHandle(source);
        if (!ok || !catalog.parse(reinterpret_cast<const char*>(buffer), n) ||
            count != catalog.count + 1) return false;
        Entry &marker = catalog.files[catalog.count];
        wcscpy_s(marker.leaf, MaxLeaf, Manifest);
        marker.bytes = n;
        marker.crc = crc32(buffer, n);
        total = n;
        for (unsigned i = 0; i < catalog.count; ++i) total += catalog.files[i].bytes;
        return total == bytes;
    }

    bool connected() const {
        CE_VOLUME_INFO now;
        return mounted(root, now) && !lstrcmpiW(drive.szStoreName, now.szStoreName);
    }

    bool prepare(const WCHAR *selected) {
        if (!findUsb(root) || wcscmp(selected, root) || !mounted(root, drive))
            return job.fail(L"USB disconnected");
        if ((drive.dwAttributes & CE_VOLUME_ATTRIBUTE_READONLY) || !freeSpace(root, total + 2 * MiB))
            return job.fail(L"Check USB space and write access");
        SYSTEMTIME t;
        GetLocalTime(&t);
        WCHAR base[64], path[MAX_PATH];
        wsprintfW(base, L"%scapture-%04d%02d%02d-%02d%02d%02d", root,
            t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        for (unsigned index = 0; index < 100; ++index) {
            if (index) wsprintfW(path, L"%s-%02d", base, index);
            else wcscpy_s(path, MAX_PATH, base);
            if (!destination.set(path) || !connected()) break;
            if (CreateDirectoryW(path, NULL)) return true;
            if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) break;
        }
        return job.fail(L"Could not create USB folder");
    }

    // One bounded buffer for the entire transfer. The progress bar covers
    // both passes, with 100% reserved for the completion marker.
    bool transfer(const WCHAR *path, const Entry &entry, Output *output) {
        if (!connected()) return false;
        HANDLE input = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                                   OPEN_EXISTING, 0, NULL);
        if (input == INVALID_HANDLE_VALUE) return false;
        DWORD high = 0, left = entry.bytes, crc = 0xffffffffUL;
        bool ok = GetFileSize(input, &high) == left && !high;
        while (ok && left) {
            DWORD n = left < chunk ? left : chunk, got = 0;
            ok = ReadFile(input, buffer, n, &got, NULL) && got == n &&
                 (!output || output->write(buffer, n));
            if (!ok) break;
            crc = updateCRC(crc, buffer, n);
            processed += n;
            left -= n;
            int value = static_cast<int>(processed * 999 / (2 * total));
            if (progress != value) {
                progress = value;
                job.update(output ? L"Copying to USB" : L"Verifying USB copy", progress);
            }
        }
        return CloseHandle(input) && ok && ~crc == entry.crc;
    }

    bool run(const WCHAR *usb, const LocalPaths &local) {
        if (!prepare(usb)) return false;
        processed = 0;
        progress = 0;
        job.update(L"Copying to USB", 0);
        // Keep the marker under its .partial name until every USB file has
        // been closed, re-opened and checked against the capture-time CRC.
        Output marker;
        for (unsigned i = 0; i <= catalog.count; ++i) {
            const Entry &entry = catalog.files[i];
            WCHAR path[MAX_PATH];
            wsprintfW(path, L"%s\\%s", local.folder, entry.leaf);
            Output part;
            Output &out = i == catalog.count ? marker : part;
            if (!connected() || !out.begin(destination, entry.leaf) ||
                !transfer(path, entry, &out) || !out.closeChecked() ||
                (i != catalog.count && !out.publish()))
                return job.fail(connected() ? L"USB copy failed. Check files and drive" :
                                              L"USB disconnected. Copy incomplete");
        }
        job.update(L"Verifying USB copy", progress);
        for (unsigned i = 0; i <= catalog.count; ++i) {
            const Entry &entry = catalog.files[i];
            WCHAR path[MAX_PATH];
            wsprintfW(path, L"%s\\%s", destination.out, entry.leaf);
            if (!transfer(i == catalog.count ? marker.temp : path, entry, NULL))
                return job.fail(connected() ? L"USB verification failed" :
                                              L"USB disconnected. Copy incomplete");
        }
        if (!connected() || !marker.publish()) return job.fail(L"Could not finish USB copy");
        job.update(L"Copy finished", 1000);
        return true;
    }
};

} // namespace Capture
