// Lists and checks images of disks on a card in the memory, with the FatFs of the SDK.
#include <cstdio>
#include <cstring>
#include <vector>
#include "../src/disklist.h"
#include "../src/storage.h"
#include "check.h"
extern "C" {
#include "fatfs/diskio.h"
}

using namespace x86;
static std::vector<uint8_t> card(16 * 1024 * 1024);

// Replace the driver of the card in the SDK
extern "C" {
DSTATUS disk_initialize(BYTE) { return 0; }
DSTATUS disk_status(BYTE) { return 0; }
DRESULT disk_read(BYTE, BYTE *data, LBA_t sector, UINT count) {
    std::memcpy(data, &card[sector * 512], count * 512);
    return RES_OK;
}
DRESULT disk_write(BYTE, const BYTE *data, LBA_t sector, UINT count) {
    std::memcpy(&card[sector * 512], data, count * 512);
    return RES_OK;
}
DRESULT disk_ioctl(BYTE, BYTE command, void *data) {
    if (command == GET_SECTOR_COUNT) *static_cast<LBA_t *>(data) = card.size() / 512;
    if (command == GET_BLOCK_SIZE) *static_cast<DWORD *>(data) = 1;
    return RES_OK;
}
}

static void writeFile(const char *path, const std::vector<uint8_t> &data) {
    FIL file;
    UINT size;
    CHECK(f_open(&file, path, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
    CHECK(f_write(&file, data.data(), data.size(), &size) == FR_OK && size == data.size());
    CHECK(f_close(&file) == FR_OK);
}

int main() {
    static FATFS fileSystem;
    static uint8_t work[4096];
    const MKFS_PARM format = {FM_FAT, 0, 0, 0, 0};
    CHECK(f_mkfs("", &format, work, sizeof(work)) == FR_OK && f_mount(&fileSystem, "", 1) == FR_OK);
    CHECK(f_mkdir("/x86") == FR_OK && f_mkdir(kDiskDir) == FR_OK);
    DiskEntry entries[10];
    int last = -1;
    CHECK(listDisks(entries, 10, last) == 0 && last == 0);

    std::vector<uint8_t> disk(4096);
    disk[510] = 0x55;
    disk[511] = 0xaa;
    std::vector<uint8_t> cd(40960);
    std::memcpy(&cd[0x8001], "CD001", 5);
    writeFile("/x86/disks/Zeta.img", disk);
    writeFile("/x86/disks/alpha_linux (virt 3.25.1).IMG", disk);
    writeFile("/x86/disks/._alpha_linux (virt 3.25.1).IMG", disk);
    writeFile("/x86/disks/Notes.txt", disk);
    writeFile("/x86/disks/Odd.img", std::vector<uint8_t>(disk.begin(), disk.end() - 1));
    writeFile("/x86/disks/Nothing.img", {});
    writeFile("/x86/disks/Data.img", std::vector<uint8_t>(4096));
    writeFile("/x86/disks/Ubuntu.iso", cd);
    CHECK(f_mkdir("/x86/disks/Folder.img") == FR_OK);

    // By name, without the extension, with spaces for underscores
    const char *titles[] = {"alpha linux (virt 3.25.1)", "Data", "Nothing", "Odd", "Ubuntu", "Zeta"};
    CHECK(listDisks(entries, 10, last) == 6 && last == 0);
    for (int i = 0; i < 6; ++i) CHECK(std::strcmp(entries[i].title, titles[i]) == 0);
    CHECK(listDisks(entries, 2, last) == 2);

    // Only the right ones start
    CHECK(listDisks(entries, 10, last) == 6);
    const char *problems[] = {nullptr, "A PC cannot start from this disk", "This is not an image of a disk", "This is not an image of a disk", nullptr, nullptr};
    const char *names[] = {"alpha_linux (virt 3.25.1).IMG", "", "", "", "Ubuntu.iso", "Zeta.img"};
    for (int i = 0; i < 6; ++i) {
        char name[256] = "";
        const char *problem = checkDisk(entries[i], name, sizeof(name));
        CHECK(problems[i] ? problem && std::strcmp(problem, problems[i]) == 0 : !problem && std::strcmp(name, names[i]) == 0);
    }
    char shortName[9]; // Just enough for Zeta.img
    CHECK(checkDisk(entries[5], shortName, sizeof(shortName)) == nullptr && checkDisk(entries[0], shortName, sizeof(shortName)) != nullptr);

    // The one that was chosen last is selected
    rememberDisk("Ubuntu.iso");
    CHECK(listDisks(entries, 10, last) == 6 && last == 4);
    CHECK(f_unlink("/x86/disks/Ubuntu.iso") == FR_OK);
    CHECK(listDisks(entries, 10, last) == 5 && last == 0);
    // A file that has gone since the list was made
    rememberDisk("Zeta.img");
    CHECK(listDisks(entries, 10, last) == 5 && last == 4);
    CHECK(f_unlink("/x86/disks/Zeta.img") == FR_OK);
    char name[256];
    CHECK(std::strcmp(checkDisk(entries[4], name, sizeof(name)), "Cannot read the SD card") == 0);
    std::puts("Disks of the PC passed");
}
