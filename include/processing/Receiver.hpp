#pragma once

#include "core/TelemetryData.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "network/UdpReceiver.hpp"
#include "processing/ReceivedTelemetry.hpp"
#include <atomic>
#include <memory>
#include <thread>

namespace processing {

class Receiver {
public:
  Receiver(std::unique_ptr<network::UdpReceiver> recv,
           core::ThreadSafeQueue<ReceivedTelemetry>& ingress_queue);
  ~Receiver();

  Receiver(const Receiver&) = delete;
  Receiver& operator=(const Receiver&) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  std::unique_ptr<network::UdpReceiver> recv_;
  core::ThreadSafeQueue<ReceivedTelemetry>* ingress_queue_;
  std::atomic<bool> running_{false};
  std::thread thread_;
};

}  // namespace processing
