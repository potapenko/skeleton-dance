#pragma once
#include <cstdint>

// FNV-1a of the complete authorised curve book. See the calibration
// digest in the rebuild guide. Keep previous versions with their takes.
namespace laugh {
inline constexpr std::uint64_t seal=0x066ef8a63303964dULL;
}
