#pragma once

#include "core/TelemetryData.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "logging/LogFileHeader.hpp"
#include <chrono>
#include <filesystem>
#include <atomic>
#include <thread>

namespace logging {

class ReplayEngine {
public:
  ReplayEngine(core::ThreadSafeQueue<core::TelemetryData>& output_queue,
               const std::filesystem::path& log_path,
               double speed_multiplier = 1.0);
  ~ReplayEngine();

  ReplayEngine(const ReplayEngine&) = delete;
  ReplayEngine& operator=(const ReplayEngine&) = delete;

  void start();
  void stop();
  void join();
  bool valid() const { return valid_; }

private:
  void run();

  core::ThreadSafeQueue<core::TelemetryData>* output_queue_;
  std::filesystem::path log_path_;
  double speed_multiplier_;
  std::atomic<bool> running_{false};
  bool valid_{false};
  std::thread thread_;
};

}  // namespace logging
