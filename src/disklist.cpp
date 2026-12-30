#include "disklist.h"
#include <cstdio>
#include <cstring>
#include <strings.h>
#include "fatfs/ff.h"
#include "storage.h"

namespace x86 {
namespace {
bool isDisk(const FILINFO &info) {
    // macOS adds a hidden file that starts with a dot for each file
    if (info.fattrib & (AM_DIR | AM_HID) || info.fname[0] == '.') return false;
    const char *dot = std::strrchr(info.fname, '.');
    return dot && (strcasecmp(dot, ".img") == 0 || strcasecmp(dot, ".iso") == 0);
}

// Too large for the stack
struct Work { DIR folder; FILINFO info; FIL file; char last[256]; };

void readLast(Work &work) {
    static_assert(sizeof(Work::last) >= sizeof(FILINFO::fname));
    work.last[0] = 0;
    UINT length = 0;
    if (f_open(&work.file, kLastDiskFile, FA_READ) != FR_OK) return;
    if (f_read(&work.file, work.last, sizeof(work.last) - 1, &length) != FR_OK) length = 0;
    work.last[length] = 0;
    f_close(&work.file);
}

// Without the extension, and with what the fonts have
void setTitle(DiskEntry &entry, const char *name) {
    const size_t length = std::strrchr(name, '.') - name;
    size_t i = 0;
    for (; i < length && i + 1 < sizeof(entry.title); ++i) entry.title[i] = name[i] == '_' ? ' ' : name[i];
    entry.title[i] = 0;
}
}

int listDisks(DiskEntry *entries, int maxCount, int &last) {
    Work *work = new Work;
    readLast(*work);
    int count = 0, lastNumber = -1;
    if (f_opendir(&work->folder, kDiskDir) == FR_OK) {
        for (uint16_t number = 0; count < maxCount && f_readdir(&work->folder, &work->info) == FR_OK && work->info.fname[0]; ++number) {
            if (!isDisk(work->info)) continue;
            // Sorted as they come
            DiskEntry entry;
            setTitle(entry, work->info.fname);
            entry.number = number;
            if (std::strcmp(work->info.fname, work->last) == 0) lastNumber = number;
            int at = count++;
            for (; at > 0 && strcasecmp(entries[at - 1].title, entry.title) > 0; --at) entries[at] = entries[at - 1];
            entries[at] = entry;
        }
        f_closedir(&work->folder);
    }
    last = 0;
    for (int i = 0; i < count; ++i)
        if (entries[i].number == lastNumber) last = i;
    delete work;
    return count;
}

const char *checkDisk(const DiskEntry &entry, char *name, size_t size) {
    Work *work = new Work;
    const char *problem = "Cannot read the SD card";
    bool found = f_opendir(&work->folder, kDiskDir) == FR_OK;
    for (int i = 0; found && i <= entry.number; ++i) found = f_readdir(&work->folder, &work->info) == FR_OK && work->info.fname[0];
    if (found) f_closedir(&work->folder);
    // Files can have changed since the list was made
    DiskEntry now;
    if (found && isDisk(work->info)) setTitle(now, work->info.fname);
    found = found && isDisk(work->info) && std::strcmp(now.title, entry.title) == 0;
    if (found && std::snprintf(name, size, "%s", work->info.fname) < static_cast<int>(size)) {
        char path[sizeof("/x86/disks/") + sizeof(work->info.fname)];
        std::snprintf(path, sizeof(path), "%s/%s", kDiskDir, work->info.fname);
        if (f_open(&work->file, path, FA_READ) == FR_OK) {
            // The first sector of a disk that a PC can start from ends with a mark. A CD has a name in its sector 16.
            uint8_t mark[2] = {};
            char cd[5] = {};
            UINT length = 0;
            const FSIZE_t fileSize = f_size(&work->file);
            const bool isCd = f_lseek(&work->file, 0x8001) == FR_OK && f_read(&work->file, cd, sizeof(cd), &length) == FR_OK &&
                length == sizeof(cd) && std::memcmp(cd, "CD001", sizeof(cd)) == 0;
            const bool isRead = f_lseek(&work->file, 510) == FR_OK && f_read(&work->file, mark, sizeof(mark), &length) == FR_OK && length == sizeof(mark);
            if (fileSize < 512 || fileSize % 512) problem = "This is not an image of a disk";
            else if (isCd || (mark[0] == 0x55 && mark[1] == 0xaa)) problem = nullptr;
            else if (isRead) problem = "A PC cannot start from this disk";
            f_close(&work->file);
        }
    }
    delete work;
    return problem;
}

void rememberDisk(const char *name) {
    FIL *file = new FIL;
    UINT length;
    if (f_open(file, kLastDiskFile, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
        f_write(file, name, std::strlen(name), &length);
        f_close(file);
    }
    delete file;
}
}
