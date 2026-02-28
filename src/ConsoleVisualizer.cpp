#include "visualization/ConsoleVisualizer.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>

namespace visualization {

ConsoleVisualizer::ConsoleVisualizer(core::ThreadSafeQueue<core::TelemetryData>& queue,
                                     processing::TelemetryProcessor* processor,
                                     std::atomic<bool>* running)
    : queue_(&queue), processor_(processor), running_(running) {}

ConsoleVisualizer::~ConsoleVisualizer() {
  stop();
  join();
}

void ConsoleVisualizer::start() {
  thread_ = std::thread(&ConsoleVisualizer::run, this);
}

void ConsoleVisualizer::stop() {
  queue_->shutdown();
}

void ConsoleVisualizer::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void ConsoleVisualizer::run() {
  core::TelemetryData data;
  const auto display_interval = std::chrono::milliseconds(100);
  auto next_display = std::chrono::steady_clock::now();

  while (queue_->pop(data)) {
    auto now = std::chrono::steady_clock::now();
    if (now >= next_display) {
      next_display = now + display_interval;
      double loss_pct = 0.0;
      double avg_latency_ms = 0.0;
      double max_latency_ms = 0.0;
      if (processor_) {
        auto s = processor_->get_stats();
        if (s.total_packets > 0) {
          loss_pct = 100.0 * static_cast<double>(s.dropped_packets) /
              static_cast<double>(s.total_packets + s.dropped_packets);
        }
        avg_latency_ms = s.rolling_avg_latency_ms;
        max_latency_ms = s.max_latency_ms;
      }
      std::cout << "\r[VIS] Alt: " << std::fixed << std::setprecision(1) << data.altitude_m
                << " m  Vel: " << data.velocity_mps << " m/s  R/P/Y: " << data.roll_deg << " / "
                << data.pitch_deg << " / " << data.yaw_deg << "   "
                << "Loss: " << std::setprecision(1) << loss_pct << "%  "
                << "Avg lat: " << avg_latency_ms << " ms  Max: " << max_latency_ms << " ms    "
                << std::flush;
      if (running_ && !running_->load(std::memory_order_relaxed)) break;
    }
  }
  std::cout << "\n";
}

}  // namespace visualization
