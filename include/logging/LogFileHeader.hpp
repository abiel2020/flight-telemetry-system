#pragma once

#include <cstdint>
#include <cstring>

namespace logging {

#pragma pack(push, 1)
struct LogFileHeader {
  static constexpr std::uint32_t magic = 0x4D4C5446;  // "FTLM" in little-endian
  static constexpr std::uint32_t version = 1;

  std::uint32_t magic_value{magic};
  std::uint32_t version_value{version};
  std::uint32_t struct_size{0};
  std::uint64_t start_time_ns{0};
  std::uint64_t end_time_ns{0};
  std::uint8_t endianness{1};  // 1 = little
  std::uint8_t reserved[7]{};

  static constexpr std::size_t size() { return sizeof(LogFileHeader); }
};
#pragma pack(pop)

}  // namespace logging
