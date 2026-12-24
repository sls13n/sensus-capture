#pragma once

#include "../Catalog.h"

namespace Ihu30 {

const char deviceName[] = "ihu-3.0";
const unsigned partMiB = 256;
const unsigned sectors = 13533184;
const unsigned norBytes = 8 * Capture::MiB;

// A complete IHU-3.0 set is NOR, consecutive eMMC parts, then emmc.txt.
// The worker writes capture.txt last and only after both readers succeed.
inline bool complete(const Capture::Catalog &catalog) {
    const unsigned sizeMiB = sectors / 2048;
    const unsigned parts = (sizeMiB + partMiB - 1) / partMiB;
    if (strcmp(catalog.device, deviceName) || catalog.count != parts + 2 ||
        wcscmp(catalog.files[0].leaf, L"nor-full.bin") ||
        catalog.files[0].bytes != norBytes) return false;
    for (unsigned i = 0; i < parts; ++i) {
        wchar_t expected[] = L"emmc-000.bin";
        expected[5] += i / 100;
        expected[6] += i / 10 % 10;
        expected[7] += i % 10;
        const unsigned remaining = sizeMiB - i * partMiB;
        const Capture::Entry &part = catalog.files[i+1];
        if (wcscmp(part.leaf, expected) ||
            part.bytes != (remaining < partMiB ? remaining : partMiB) * Capture::MiB)
            return false;
    }
    const Capture::Entry &last = catalog.files[parts+1];
    return !wcscmp(last.leaf, L"emmc.txt") && last.bytes < 8192;
}

} // namespace Ihu30
