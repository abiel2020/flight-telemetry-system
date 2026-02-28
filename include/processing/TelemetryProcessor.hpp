#pragma once

#include "core/TelemetryData.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "processing/ReceivedTelemetry.hpp"
#include <atomic>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>

namespace processing {

struct ProcessorStats {
  std::uint64_t total_packets{0};
  std::uint64_t dropped_packets{0};
  double rolling_avg_latency_ms{0.0};
  double max_latency_ms{0.0};
  std::uint64_t last_packet_id{0};
};

class TelemetryProcessor {
public:
  static constexpr std::size_t latency_window_size = 100;

  TelemetryProcessor(core::ThreadSafeQueue<ReceivedTelemetry>& ingress,
                     core::ThreadSafeQueue<core::TelemetryData>& visualization_queue,
                     core::ThreadSafeQueue<core::TelemetryData>& logging_queue);
  ~TelemetryProcessor();

  TelemetryProcessor(const TelemetryProcessor&) = delete;
  TelemetryProcessor& operator=(const TelemetryProcessor&) = delete;

  void start();
  void stop();
  void join();
  ProcessorStats get_stats() const;

private:
  void run();

  core::ThreadSafeQueue<ReceivedTelemetry>* ingress_;
  core::ThreadSafeQueue<core::TelemetryData>* visualization_queue_;
  core::ThreadSafeQueue<core::TelemetryData>* logging_queue_;
  std::atomic<bool> running_{false};
  std::thread thread_;

  mutable std::mutex stats_mutex_;
  std::uint64_t last_packet_id_{0};
  std::uint64_t total_packets_{0};
  std::uint64_t dropped_packets_{0};
  std::deque<double> latency_samples_;
  double max_latency_ms_{0.0};
};

}  // namespace processing
