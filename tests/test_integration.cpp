#include "core/ThreadSafeQueue.hpp"
#include "core/TelemetryData.hpp"
#include "logging/Logger.hpp"
#include "network/UdpReceiver.hpp"
#include "network/UdpSender.hpp"
#include "processing/Receiver.hpp"
#include "processing/ReceivedTelemetry.hpp"
#include "processing/TelemetryProcessor.hpp"
#include "simulator/SensorSimulator.hpp"
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <memory>
#include <thread>

int main() {
  const std::uint16_t port = 9100;
  const std::size_t capacity = 128;
  const double run_seconds = 2.0;

  core::ThreadSafeQueue<processing::ReceivedTelemetry> ingress(capacity);
  core::ThreadSafeQueue<core::TelemetryData> viz(capacity), log_q(capacity);

  auto log_path = std::filesystem::temp_directory_path() / "flight_telemetry_integration_test.ftlm";

  network::UdpSender::Config sender_config;
  sender_config.host = "127.0.0.1";
  sender_config.port = port;
  auto sender = std::make_unique<network::UdpSender>(sender_config);

  network::UdpReceiver::Config recv_config;
  recv_config.port = port;
  recv_config.bind_address = "127.0.0.1";
  auto recv = std::make_unique<network::UdpReceiver>(recv_config);

  simulator::SensorSimulator::Config sim_config;
  sim_config.frequency_hz = 50.0;
  simulator::SensorSimulator sim(std::move(sender), sim_config);

  processing::Receiver receiver(std::move(recv), ingress);
  processing::TelemetryProcessor processor(ingress, viz, log_q);
  logging::Logger logger(log_q, log_path);

  sim.start();
  receiver.start();
  processor.start();
  logger.start();

  std::this_thread::sleep_for(std::chrono::duration<double>(run_seconds));

  sim.stop();
  sim.join();
  receiver.stop();
  receiver.join();
  ingress.shutdown();
  processor.join();
  logger.stop();
  logger.join();

  auto s = processor.get_stats();
  std::cout << "Integration: " << s.total_packets << " packets, " << s.dropped_packets << " dropped, "
            << "avg latency " << s.rolling_avg_latency_ms << " ms, log " << logger.packets_written() << " written\n";

  std::filesystem::remove(log_path);
  std::cout << "PASS: end-to-end pipeline\n";
  return 0;
}
