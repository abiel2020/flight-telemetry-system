#include "processing/Receiver.hpp"
#include "core/TelemetryData.hpp"
#include <chrono>
#include <cstring>

namespace processing {

Receiver::Receiver(std::unique_ptr<network::UdpReceiver> recv,
                   core::ThreadSafeQueue<ReceivedTelemetry>& ingress_queue)
    : recv_(std::move(recv)), ingress_queue_(&ingress_queue) {}

Receiver::~Receiver() {
  stop();
  join();
}

void Receiver::start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread(&Receiver::run, this);
}

void Receiver::stop() {
  running_.store(false);
  recv_->close();
}

void Receiver::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void Receiver::run() {
  std::vector<std::uint8_t> buf(core::TelemetryData::serialized_size());
  while (running_.load(std::memory_order_relaxed)) {
    try {
      auto result = recv_->receive(buf.data(), buf.size());
      if (!result) continue;
      if (result->bytes_received != core::TelemetryData::serialized_size()) continue;
      ReceivedTelemetry rt;
      if (!core::TelemetryData::deserialize(buf.data(), result->bytes_received, rt.data)) continue;
      rt.receive_timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
          std::chrono::steady_clock::now().time_since_epoch()).count();
      ingress_queue_->push(rt);
    } catch (const std::exception&) {
      if (!running_.load(std::memory_order_relaxed)) break;
      throw;
    }
  }
}

}  // namespace processing
