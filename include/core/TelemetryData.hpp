#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <cstring>

namespace core {

#pragma pack(push, 1)
struct TelemetryData {
  std::uint32_t version{1};
  std::uint64_t timestamp_ns{0};
  double latitude{0.0};
  double longitude{0.0};
  double altitude_m{0.0};
  double velocity_mps{0.0};
  double roll_deg{0.0};
  double pitch_deg{0.0};
  double yaw_deg{0.0};
  float engine_temp_c{0.0f};
  float fuel_level_percent{0.0f};
  std::uint32_t status_flags{0};
  std::uint64_t packet_id{0};

  static constexpr std::size_t serialized_size() {
    return sizeof(TelemetryData);
  }

  std::vector<std::uint8_t> serialize() const {
    std::vector<std::uint8_t> buf(serialized_size());
    std::memcpy(buf.data(), this, serialized_size());
    return buf;
  }

  /** Returns true and fills out if buffer has exact size. */
  static bool deserialize(const std::uint8_t* data, std::size_t size, TelemetryData& out) {
    if (data == nullptr || size != serialized_size()) {
      return false;
    }
    std::memcpy(&out, data, serialized_size());
    return true;
  }
};
#pragma pack(pop)

}  // namespace core
