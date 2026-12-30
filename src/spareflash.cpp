#include "spareflash.h"
#include <cstring>
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "engine/applink.h"

extern "C" char __flash_binary_end;

namespace x86 {
namespace {
constexpr uint32_t kBlockSize = SpareFlash::kBlockPages * RamPager::kPageSize;
static_assert(kBlockSize == FLASH_BLOCK_SIZE);
// The slot ends earlier if the firmware brings programs behind it, and its last block belongs to the firmware
uint32_t end() { return appSlotEnd(reinterpret_cast<const AppBundle *>(APP_BUNDLE_ADDRESS)) - XIP_BASE - kBlockSize; }
uint32_t start() { return (reinterpret_cast<uintptr_t>(&__flash_binary_end) - XIP_BASE + kBlockSize - 1) & ~(kBlockSize - 1); }
}

uint32_t programChecksum() { return reinterpret_cast<const AppHeader *>(APP_ADDRESS)->checksum; }

uint32_t ProgramFlash::blocks() const {
    const uint32_t count = end() > start() ? (end() - start()) / kBlockSize : 0;
    return count < 64 ? count : 64;
}
// Nothing may read the flash in the meantime. The other core is not running.
void ProgramFlash::erase(uint32_t block) {
    if (block >= blocks()) return;
    const uint32_t state = save_and_disable_interrupts();
    flash_range_erase(start() + block * kBlockSize, kBlockSize);
    restore_interrupts(state);
}
bool ProgramFlash::write(uint32_t page, const uint8_t *data) {
    if (page >= blocks() * kBlockPages) return false;
    const uint32_t state = save_and_disable_interrupts();
    flash_range_program(start() + page * RamPager::kPageSize, data, RamPager::kPageSize);
    restore_interrupts(state);
    return std::memcmp(read(page), data, RamPager::kPageSize) == 0;
}
// Past the cache of the flash, which has the code of this program
const uint8_t *ProgramFlash::read(uint32_t page) const {
    return reinterpret_cast<const uint8_t *>(XIP_NOCACHE_NOALLOC_BASE + start() + page * RamPager::kPageSize);
}
}
