#pragma once
#include <stddef.h>
#include <stdint.h>

namespace x86 {
constexpr const char *kLastDiskFile = "/x86/last.txt"; // The name of the disk that was chosen last

// An image in kDiskDir, after Storage::mount
struct DiskEntry {
    char title[48]; // The name of the file without its extension, as far as it fits
    uint16_t number; // Position in the folder
};

// Lists the .img and .iso files by name. Returns how many there are, up to maxCount, and the
// one that was chosen last, or 0.
int listDisks(DiskEntry *entries, int maxCount, int &last);

// Finds the name of the file of an entry. Returns nullptr if a PC can start from it, or why not.
const char *checkDisk(const DiskEntry &entry, char *name, size_t size);

// Selects it the next time
void rememberDisk(const char *name);
}
