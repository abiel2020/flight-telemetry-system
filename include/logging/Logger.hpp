#pragma once

#include "core/TelemetryData.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "logging/LogFileHeader.hpp"
#include <atomic>
#include <fstream>
#include <memory>
#include <filesystem>
#include <thread>

namespace logging {

class Logger {
public:
  Logger(core::ThreadSafeQueue<core::TelemetryData>& queue,
        const std::filesystem::path& log_path);
  ~Logger();

  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;

  void start();
  void stop();
  void join();
  std::uint64_t packets_written() const { return packets_written_.load(); }

private:
  void run();

  core::ThreadSafeQueue<core::TelemetryData>* queue_;
  std::filesystem::path log_path_;
  std::atomic<bool> running_{false};
  std::atomic<std::uint64_t> packets_written_{0};
  std::thread thread_;
};

}  // namespace logging
