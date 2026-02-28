#pragma once

#include "core/TelemetryData.hpp"
#include "network/UdpSender.hpp"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>

namespace simulator {

class SensorSimulator {
public:
  struct Config {
    double frequency_hz = 50.0;
    double packet_drop_probability = 0.0;   // 0.0 .. 1.0
    std::chrono::microseconds extra_delay_us{0};
  };

  SensorSimulator(std::unique_ptr<network::UdpSender> sender, const Config& config);
  ~SensorSimulator();

  SensorSimulator(const SensorSimulator&) = delete;
  SensorSimulator& operator=(const SensorSimulator&) = delete;

  void start();
  void stop();
  void join();

private:
  void run();

  std::unique_ptr<network::UdpSender> sender_;
  Config config_;
  std::atomic<bool> running_{false};
  std::thread thread_;
  std::uint64_t packet_id_{0};
  std::chrono::steady_clock::time_point next_tick_;
  double phase_{0.0};
};

}  // namespace simulator
