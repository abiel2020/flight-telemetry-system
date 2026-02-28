#include "processing/TelemetryProcessor.hpp"
#include <chrono>
#include <numeric>

namespace processing {

TelemetryProcessor::TelemetryProcessor(
    core::ThreadSafeQueue<ReceivedTelemetry>& ingress,
    core::ThreadSafeQueue<core::TelemetryData>& visualization_queue,
    core::ThreadSafeQueue<core::TelemetryData>& logging_queue)
    : ingress_(&ingress), visualization_queue_(&visualization_queue), logging_queue_(&logging_queue) {}

TelemetryProcessor::~TelemetryProcessor() {
  stop();
  join();
}

void TelemetryProcessor::start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread(&TelemetryProcessor::run, this);
}

void TelemetryProcessor::stop() {
  running_.store(false);
}

void TelemetryProcessor::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

ProcessorStats TelemetryProcessor::get_stats() const {
  std::lock_guard lock(stats_mutex_);
  ProcessorStats s;
  s.total_packets = total_packets_;
  s.dropped_packets = dropped_packets_;
  s.last_packet_id = last_packet_id_;
  s.max_latency_ms = max_latency_ms_;
  if (!latency_samples_.empty()) {
    s.rolling_avg_latency_ms = std::accumulate(latency_samples_.begin(), latency_samples_.end(), 0.0)
        / static_cast<double>(latency_samples_.size());
  }
  return s;
}

void TelemetryProcessor::run() {
  ReceivedTelemetry rt;
  while (ingress_->pop(rt)) {
    const core::TelemetryData& d = rt.data;
    std::uint64_t latency_ns = rt.receive_timestamp_ns - d.timestamp_ns;
    double latency_ms = static_cast<double>(latency_ns) / 1e6;

    {
      std::lock_guard lock(stats_mutex_);
      total_packets_++;
      if (last_packet_id_ != 0 && d.packet_id > last_packet_id_ + 1) {
        dropped_packets_ += (d.packet_id - last_packet_id_ - 1);
      }
      last_packet_id_ = d.packet_id;
      if (latency_ms > max_latency_ms_) max_latency_ms_ = latency_ms;
      latency_samples_.push_back(latency_ms);
      if (latency_samples_.size() > latency_window_size) {
        latency_samples_.pop_front();
      }
    }

    visualization_queue_->push(d);
    logging_queue_->push(d);
  }
}

}  // namespace processing
