#pragma once

#include "core/TelemetryData.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "processing/TelemetryProcessor.hpp"
#include <atomic>
#include <thread>

namespace visualization {

class ConsoleVisualizer {
public:
  ConsoleVisualizer(core::ThreadSafeQueue<core::TelemetryData>& queue,
                    processing::TelemetryProcessor* processor,
                    std::atomic<bool>* running);
  ~ConsoleVisualizer();

  ConsoleVisualizer(const ConsoleVisualizer&) = delete;
  ConsoleVisualizer& operator=(const ConsoleVisualizer&) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  core::ThreadSafeQueue<core::TelemetryData>* queue_;
  processing::TelemetryProcessor* processor_;
  std::atomic<bool>* running_;
  std::thread thread_;
};

}  // namespace visualization
