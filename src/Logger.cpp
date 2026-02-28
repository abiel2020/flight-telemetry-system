#include "logging/Logger.hpp"
#include "core/TelemetryData.hpp"
#include <chrono>
#include <cstring>

namespace logging {

Logger::Logger(core::ThreadSafeQueue<core::TelemetryData>& queue,
               const std::filesystem::path& log_path)
    : queue_(&queue), log_path_(log_path) {}

Logger::~Logger() {
  stop();
  join();
}

void Logger::start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread(&Logger::run, this);
}

void Logger::stop() {
  running_.store(false);
  queue_->shutdown();
}

void Logger::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void Logger::run() {
  std::ofstream out(log_path_, std::ios::binary);
  if (!out) return;

  LogFileHeader header;
  header.struct_size = static_cast<std::uint32_t>(core::TelemetryData::serialized_size());
  header.start_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count();
  header.end_time_ns = 0;

  out.write(reinterpret_cast<const char*>(&header), sizeof(header));
  if (!out) return;

  core::TelemetryData data;
  std::vector<std::uint8_t> buf(core::TelemetryData::serialized_size());
  while (queue_->pop(data)) {
    std::memcpy(buf.data(), &data, core::TelemetryData::serialized_size());
    out.write(reinterpret_cast<const char*>(buf.data()), core::TelemetryData::serialized_size());
    if (!out) return;
    packets_written_++;
  }

  header.end_time_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count();
  out.seekp(0);
  out.write(reinterpret_cast<const char*>(&header), sizeof(header));
  out.flush();
}

}  // namespace logging
