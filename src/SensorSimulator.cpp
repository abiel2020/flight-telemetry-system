#include "simulator/SensorSimulator.hpp"
#include <cmath>
#include <random>
#include <thread>

namespace simulator {

SensorSimulator::SensorSimulator(std::unique_ptr<network::UdpSender> sender, const Config& config)
    : sender_(std::move(sender)), config_(config) {
  next_tick_ = std::chrono::steady_clock::now();
}

SensorSimulator::~SensorSimulator() {
  stop();
  join();
}

void SensorSimulator::start() {
  if (running_.exchange(true)) return;
  thread_ = std::thread(&SensorSimulator::run, this);
}

void SensorSimulator::stop() {
  running_.store(false);
}

void SensorSimulator::join() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void SensorSimulator::run() {
  const auto period = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
      std::chrono::duration<double>(1.0 / config_.frequency_hz));
  std::mt19937 rng(static_cast<unsigned>(std::hash<std::thread::id>{}(std::this_thread::get_id()) + 1));
  std::uniform_real_distribution<double> drop_dist(0.0, 1.0);

  while (running_.load(std::memory_order_relaxed)) {
    auto now = std::chrono::steady_clock::now();
    if (now < next_tick_) {
      std::this_thread::sleep_for(next_tick_ - now);
    }
    next_tick_ += period;

    core::TelemetryData data;
    data.version = 1;
    data.timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    data.packet_id = ++packet_id_;

    phase_ += 0.02;
    data.altitude_m = 1000.0 + 300.0 * std::sin(phase_);
    data.velocity_mps = 40.0 + 0.01 * static_cast<double>(packet_id_);
    data.roll_deg = 5.0 * std::sin(phase_ * 1.3);
    data.pitch_deg = -3.0 * std::sin(phase_ * 0.7);
    data.yaw_deg = std::fmod(phase_ * 10.0, 360.0);
    data.latitude = 37.5 + 0.0001 * std::sin(phase_);
    data.longitude = -122.0 + 0.0001 * std::cos(phase_);
    data.engine_temp_c = 85.0f + 5.0f * static_cast<float>(std::sin(phase_ * 0.5));
    data.fuel_level_percent = 75.0f - 0.001f * static_cast<float>(packet_id_);
    data.status_flags = 0;

    if (config_.packet_drop_probability > 0.0 && drop_dist(rng) < config_.packet_drop_probability) {
      continue;
    }
    if (config_.extra_delay_us.count() > 0) {
      std::this_thread::sleep_for(config_.extra_delay_us);
    }

    auto buf = data.serialize();
    sender_->send(buf.data(), buf.size());
  }
}

}  // namespace simulator
