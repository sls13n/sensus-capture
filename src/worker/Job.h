#pragma once

#include "../Session.h"
#include <ce_dump.h>

namespace Capture {

// One native process performs one operation. Progress is updated in tenths
// of a percent, independently of the QML event loop.
class Job {
public:
    Session channel;

    bool cancelled() const { return channel.data()->cancelled; }

    void update(const WCHAR *text, int progress) {
        if (!channel.lock()) return;
        State *state = channel.data();
        state->progress = progress;
        wcscpy_s(state->message, 128, text);
        channel.unlock();
    }

    bool fail(const WCHAR *reason) {
        update(reason, -1);
        return false;
    }

    void finish() {
        if (!channel.lock()) return;
        State *state = channel.data();
        if (state->cancelled && state->progress != 1000) {
            state->progress = -1;
            wcscpy_s(state->message, 128, L"Capture cancelled");
        }
        state->action = Idle;
        channel.unlock();
    }
};

extern Job job;

inline bool freeSpace(const WCHAR *root, ULONGLONG needed) {
    ULARGE_INTEGER bytes;
    return GetDiskFreeSpaceExW(root, &bytes, NULL, NULL) && bytes.QuadPart >= needed;
}

// Published last. A cancelled run never has a complete inventory.
class Inventory {
public:
    bool begin(const Paths &paths, const char *device) {
        if (!file.begin(paths, Manifest)) return false;
        char header[64];
        int n = sprintf_s(header, sizeof(header), "SENSUS-CAPTURE-1 %s\r\n", device);
        return n > 0 && file.write(header, n);
    }

    bool record(const WCHAR *leaf, ULONGLONG bytes, DWORD checksum) {
        char line[144];
        int n = sprintf_s(line, sizeof(line), "%08lX %lu %ls\r\n",
                          checksum, static_cast<DWORD>(bytes), leaf);
        return bytes <= 0xffffffffULL && n > 0 && file.write(line, n);
    }

    bool publish() { return file.closeChecked() && file.publish(); }

private:
    Output file;
};

} // namespace Capture
