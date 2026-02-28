#include "core/TelemetryData.hpp"
#include <cstring>
#include <iostream>
#include <vector>

int main() {
  core::TelemetryData a;
  a.version = 1;
  a.timestamp_ns = 1234567890ULL;
  a.latitude = 37.5;
  a.longitude = -122.0;
  a.altitude_m = 1000.0;
  a.velocity_mps = 42.0;
  a.roll_deg = 2.0;
  a.pitch_deg = -1.0;
  a.yaw_deg = 45.0;
  a.engine_temp_c = 90.0f;
  a.fuel_level_percent = 75.0f;
  a.status_flags = 0xAB;
  a.packet_id = 99;

  std::vector<std::uint8_t> buf = a.serialize();
  if (buf.size() != core::TelemetryData::serialized_size()) {
    std::cerr << "FAIL: serialized size " << buf.size() << " != " << core::TelemetryData::serialized_size() << "\n";
    return 1;
  }

  core::TelemetryData b;
  if (!core::TelemetryData::deserialize(buf.data(), buf.size(), b)) {
    std::cerr << "FAIL: deserialize failed\n";
    return 1;
  }

  if (std::memcmp(&a, &b, core::TelemetryData::serialized_size()) != 0) {
    std::cerr << "FAIL: round-trip mismatch\n";
    return 1;
  }

  core::TelemetryData c;
  if (core::TelemetryData::deserialize(buf.data(), buf.size() - 1, c)) {
    std::cerr << "FAIL: deserialize should reject wrong size\n";
    return 1;
  }
  if (core::TelemetryData::deserialize(nullptr, buf.size(), c)) {
    std::cerr << "FAIL: deserialize should reject null\n";
    return 1;
  }

  std::cout << "PASS: serialization round-trip and validation\n";
  return 0;
}
