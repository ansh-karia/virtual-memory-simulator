// Filename: Constants.hpp

#pragma once

#include <cstdint>

namespace vmsim
{

static constexpr std::size_t BYTES_IN_A_KB = 1024;

static constexpr std::size_t kbToBytes(std::size_t kb) 
{ return kb * BYTES_IN_A_KB; }

// All addresses are 16 bits, 2^16 bytes = 64KB
static constexpr std::size_t VIRTUAL_ADDRESS_SPACE_SIZE_KB = 64;
static constexpr std::size_t VIRTUAL_ADDRESS_SPACE_SIZE_BYTES = kbToBytes(VIRTUAL_ADDRESS_SPACE_SIZE_KB);

static constexpr std::size_t PAGE_SIZE_BYTES = 512; // 2^9 bytes

static constexpr std::size_t PAGE_TABLE_NUM_OF_ENTRIES = VIRTUAL_ADDRESS_SPACE_SIZE_BYTES / PAGE_SIZE_BYTES;

static constexpr std::size_t INPUT_FILE_MAX_LINES  = 50000;

} // namespace vmsim