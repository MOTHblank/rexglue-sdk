#pragma once

#include <cstdint>
#include <rex/system/xmemory.h>

namespace rex::graphics::fable2_memexport {

// TranslatePhysical masks addresses rather than validating them. Check the
// entire range and its guest protection before using the CPU fast path.
inline bool Accessible(memory::Memory& memory, uint64_t address,
                       uint64_t size, bool write = false) {
  constexpr uint64_t kPhysicalBytes = uint64_t{1} << 29;
  if (!size || address >= kPhysicalBytes || size > kPhysicalBytes - address)
    return false;
  const auto access = memory.GetPhysicalHeap()->QueryRangeAccess(
      uint32_t(address), uint32_t(address + size - 1));
  return access == rex::memory::PageAccess::kReadWrite ||
         (!write && access == rex::memory::PageAccess::kReadOnly);
}

}  // namespace rex::graphics::fable2_memexport
