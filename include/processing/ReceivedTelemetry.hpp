#pragma once

#include "core/TelemetryData.hpp"
#include <cstdint>

namespace processing {

struct ReceivedTelemetry {
  core::TelemetryData data;
  std::uint64_t receive_timestamp_ns{0};
};

}  // namespace processing
