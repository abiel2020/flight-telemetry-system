#include "logging/ReplayEngine.hpp"
#include "core/TelemetryData.hpp"
#include <fstream>
#include <cstring>

namespace logging {

ReplayEngine::ReplayEngine(core::ThreadSafeQueue<core::TelemetryData>& output_queue,
                           const std::filesystem::path& log_path,
                           double speed_multiplier)
    : output_queue_(&output_queue), log_path_(log_path), speed_multiplier_(speed_multiplier) {}

ReplayEngine::~ReplayEngine() {
  stop();
  join();
}

void ReplayEngine::start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread(&ReplayEngine::run, this);
}

void ReplayEngine::stop() {
  running_.store(false);
}

void ReplayEngine::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void ReplayEngine::run() {
  std::ifstream in(log_path_, std::ios::binary);
  if (!in) return;

  LogFileHeader header;
  in.read(reinterpret_cast<char*>(&header), sizeof(header));
  if (!in || header.magic_value != LogFileHeader::magic ||
      header.version_value != LogFileHeader::version ||
      header.struct_size != core::TelemetryData::serialized_size()) {
    return;
  }
  valid_ = true;

  std::uint64_t last_ts_ns = 0;
  const auto period_mult = speed_multiplier_ > 0 ? 1.0 / speed_multiplier_ : 1.0;
  std::vector<std::uint8_t> buf(header.struct_size);

  while (running_.load(std::memory_order_relaxed) &&
         in.read(reinterpret_cast<char*>(buf.data()), header.struct_size)) {
    core::TelemetryData data;
    if (!core::TelemetryData::deserialize(buf.data(), buf.size(), data)) break;
    if (last_ts_ns != 0 && speed_multiplier_ > 0) {
      std::uint64_t delta_ns = data.timestamp_ns > last_ts_ns ? (data.timestamp_ns - last_ts_ns) : 0;
      auto wait_ns = static_cast<std::uint64_t>(static_cast<double>(delta_ns) * period_mult);
      if (wait_ns < 10'000'000'000ULL) {  // cap at 10s
        std::this_thread::sleep_for(std::chrono::nanoseconds(static_cast<std::chrono::nanoseconds::rep>(wait_ns)));
      }
    }
    last_ts_ns = data.timestamp_ns;
    output_queue_->push(data);
  }
}

}  // namespace logging
