#include "../src/worker/Ihu30Format.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "../src/LocalPaths.h"

using namespace Capture;

static void checkLocalPaths() {
    LocalPaths paths;
    assert(paths.init(L"\\HDD3\\Qt\\0x00000081\\app"));
    assert(!wcscmp(paths.data, L"\\HDD3\\Qt\\0x00000081\\data"));
    assert(!wcscmp(paths.folder, L"\\HDD3\\Qt\\0x00000081\\data\\capture"));
    assert(!wcscmp(paths.pattern, L"\\HDD3\\Qt\\0x00000081\\data\\capture\\*"));
    assert(!wcscmp(paths.manifest, L"\\HDD3\\Qt\\0x00000081\\data\\capture\\capture.txt"));
    assert(paths.init(L"\\Storage Card\\Qt\\Other package\\APP"));
    assert(!wcscmp(paths.folder, L"\\Storage Card\\Qt\\Other package\\data\\capture"));
    assert(!paths.init(NULL));
    assert(!paths.init(L""));
    assert(!paths.init(L"\\app"));
    assert(!paths.init(L"\\HDD3\\app"));
    assert(!paths.init(L"Qt\\0x00000081\\app"));
    assert(!paths.init(L"\\HDD3\\Qt\\0x00000081\\data"));
    assert(!paths.init(L"\\HDD3\\Qt\\..\\app"));
    assert(!paths.init(L"\\HDD3\\Qt\\0x00000081\\\\app"));
    const std::wstring longPath = L"\\HDD3\\Qt\\" + std::wstring(220, L'x') + L"\\app";
    assert(!paths.init(longPath.c_str()));
}

static bool valid(const std::string &text) {
    Catalog entries;
    return entries.parse(text.data(), text.size()) && Ihu30::complete(entries);
}

static std::string change(std::string text, const char *from, const char *to) {
    size_t i = text.find(from);
    assert(i != std::string::npos);
    text.replace(i, strlen(from), to);
    return text;
}

int main(int argc, char **argv) {
    checkLocalPaths();
    if (argc == 2) {
        std::ifstream input(argv[1], std::ios::binary);
        std::ostringstream data;
        data << input.rdbuf();
        if (!valid(data.str())) return 1;
        std::cout << "Valid IHU-3.0 inventory" << std::endl;
        return 0;
    }
    std::string text = "SENSUS-CAPTURE-1 ihu-3.0\r\nBA3B3B71 8388608 nor-full.bin\r\n";
    for (int i = 0; i < 26; ++i) {
        char row[128];
        sprintf(row, "FF045123 %u emmc-%03d.bin\r\n", (i < 25 ? 256 : 208)*MiB, i);
        text += row;
    }
    text += "01020304 781 emmc.txt\r\n";
    assert(valid(text));
    Catalog entries;
    assert(entries.parse(text.data(), text.size()));
    assert(entries.files[0].crc == 0xba3b3b71 && entries.files[1].bytes == 256 * MiB);
    assert(entries.files[27].crc == 0x01020304);
    for (size_t i = 0; i < text.size(); ++i) assert(!valid(text.substr(0, i)));
    assert(!valid(change(text, "3.0", "9.0")));
    assert(!valid(change(text, "BA3B3B71", "BA3B3B7Z")));
    assert(!valid(change(text, "8388608", "4294967296")));
    assert(!valid(change(text, "8388608", "0")));
    assert(!valid(change(text, "nor-full.bin", "..\\nor-full.bin")));
    assert(!valid(change(text, "emmc-024", "emmc-023")));
    assert(!valid(change(text, "218103808", "268435456")));
    assert(!valid(change(text, "emmc.txt", "emmc.txt.partial")));
    assert(!valid(text + "01020304 781 emmc.txt\r\n"));
    text[10] = '\0';
    assert(!valid(text));

    assert(managedFile(L"capture.txt") && managedFile(L"capture.txt.partial"));
    assert(managedFile(L"nor-full.bin.partial") && managedFile(L"emmc-025.bin"));
    assert(managedFile(L"emmc-009.bin.partial") && managedFile(L"emmc.txt.partial"));
    assert(!managedFile(L"emmc-0000.bin") && !managedFile(L"emmc-00A.bin"));
    assert(!managedFile(L"emmc-001.bin.partial.partial") && !managedFile(L"unrelated.txt"));
    assert(!managedFile(L"..\\emmc.txt") && !managedFile(L"\\UH10\\capture.txt"));
    std::cout << "Inventory, coverage and file ownership checks passed" << std::endl;
}
