#pragma once

#include <string.h>
#include <wchar.h>

namespace Capture {

const wchar_t Manifest[] = L"capture.txt";
const unsigned MiB = 1024 * 1024;
const unsigned MaxFiles = 64;
const unsigned MaxLeaf = 48;

// Only manage files the app itself can produce. Never use a path from a
// manifest as a directory or recursively delete an unfamiliar directory.
inline bool managedFile(const wchar_t *name) {
    size_t n = wcslen(name);
    if (n >= MaxLeaf) return false;
    if (n >= 8 && !wcscmp(name + n - 8, L".partial")) n -= 8;
    return (n == 11 && !wcsncmp(name, Manifest, 11)) ||
           (n == 8 && !wcsncmp(name, L"emmc.txt", 8)) ||
           (n == 12 && !wcsncmp(name, L"nor-full.bin", 12)) ||
           (n == 12 && !wcsncmp(name, L"emmc-", 5) &&
            wcsspn(name + 5, L"0123456789") == 3 && !wcsncmp(name + 8, L".bin", 4));
}

struct Entry {
    unsigned crc;
    unsigned bytes;
    wchar_t leaf[MaxLeaf];
};

// The capture inventory is generated in publication order. Parse a counted
// buffer so a truncated last line or an embedded NUL cannot hide a bad entry.
struct Catalog {
    Entry files[MaxFiles];
    unsigned count;
    char device[32];

    bool parse(const char *data, size_t length) {
        const char header[] = "SENSUS-CAPTURE-1 ";
        const char *end = data + length;
        if (length < sizeof(header)-1 || memcmp(data, header, sizeof(header)-1)) return false;
        const char *p = data + sizeof(header)-1;
        size_t used = 0;
        while (p < end && *p != '\r') {
            if (used == sizeof(device)-1 || *p < '!' || *p > '~') return false;
            device[used++] = *p++;
        }
        device[used] = 0;
        if (!used || end - p < 2 || *p++ != '\r' || *p++ != '\n') return false;
        count = 0;
        while (p < end) {
            if (count >= MaxFiles - 1 || end - p < 14) return false;
            Entry &entry = files[count++];
            entry.crc = 0;
            for (int i = 0; i < 8; ++i) {
                char c = *p++;
                if (c >= '0' && c <= '9') entry.crc = entry.crc * 16 + c - '0';
                else if (c >= 'A' && c <= 'F') entry.crc = entry.crc * 16 + c - 'A' + 10;
                else return false;
            }
            if (*p++ != ' ') return false;
            entry.bytes = 0;
            while (p < end && *p >= '0' && *p <= '9') {
                unsigned digit = *p++ - '0';
                if (entry.bytes > (0xffffffffU - digit) / 10) return false;
                entry.bytes = 10 * entry.bytes + digit;
            }
            if (!entry.bytes || p == end || *p++ != ' ') return false;
            unsigned n = 0;
            while (p < end && *p != '\r') {
                if (n == MaxLeaf - 1 || *p < '!' || *p > '~') return false;
                entry.leaf[n++] = *p++;
            }
            entry.leaf[n] = 0;
            if (end - p < 2 || *p++ != '\r' || *p++ != '\n' ||
                !managedFile(entry.leaf) || wcsstr(entry.leaf, L".partial") ||
                !wcscmp(entry.leaf, Manifest)) return false;
        }
        return count != 0;
    }
};

} // namespace Capture
