#include "core/ThreadSafeQueue.hpp"
#include "core/TelemetryData.hpp"
#include "logging/Logger.hpp"
#include "network/UdpReceiver.hpp"
#include "network/UdpSender.hpp"
#include "processing/Receiver.hpp"
#include "processing/ReceivedTelemetry.hpp"
#include "processing/TelemetryProcessor.hpp"
#include "simulator/SensorSimulator.hpp"
#include "visualization/ConsoleVisualizer.hpp"
#include <atomic>
#include <csignal>
#include <filesystem>
#include <iostream>
#include <memory>
#include <thread>

namespace {
std::atomic<bool> g_running{true};

void signal_handler(int) {
  g_running.store(false);
}
}  // namespace

int main() {
  std::signal(SIGINT, signal_handler);

  const std::uint16_t port = 9000;
  const std::size_t queue_capacity = 256;
  const std::filesystem::path log_dir = "logs";
  std::filesystem::create_directories(log_dir);
  const auto log_path = log_dir / "telemetry.ftlm";

  core::ThreadSafeQueue<processing::ReceivedTelemetry> ingress_queue(queue_capacity);
  core::ThreadSafeQueue<core::TelemetryData> visualization_queue(queue_capacity);
  core::ThreadSafeQueue<core::TelemetryData> logging_queue(queue_capacity);

  network::UdpSender::Config sender_config;
  sender_config.host = "127.0.0.1";
  sender_config.port = port;
  auto sender = std::make_unique<network::UdpSender>(sender_config);

  network::UdpReceiver::Config recv_config;
  recv_config.bind_address = "0.0.0.0";
  recv_config.port = port;
  auto receiver_socket = std::make_unique<network::UdpReceiver>(recv_config);

  simulator::SensorSimulator::Config sim_config;
  sim_config.frequency_hz = 50.0;
  simulator::SensorSimulator simulator(std::move(sender), sim_config);

  processing::Receiver receiver(std::move(receiver_socket), ingress_queue);
  processing::TelemetryProcessor processor(ingress_queue, visualization_queue, logging_queue);
  logging::Logger logger(logging_queue, log_path);
  visualization::ConsoleVisualizer visualizer(visualization_queue, &processor, &g_running);

  simulator.start();
  receiver.start();
  processor.start();
  logger.start();
  visualizer.start();

  while (g_running.load(std::memory_order_relaxed)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  simulator.stop();
  simulator.join();
  receiver.stop();
  receiver.join();
  ingress_queue.shutdown();
  processor.join();
  logger.stop();
  visualizer.stop();
  logger.join();
  visualizer.join();

  std::cout << "Shutdown complete. Log: " << log_path << " (" << logger.packets_written() << " packets)\n";
  return 0;
}
