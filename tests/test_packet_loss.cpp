#include "processing/TelemetryProcessor.hpp"
#include "core/ThreadSafeQueue.hpp"
#include "core/TelemetryData.hpp"
#include "processing/ReceivedTelemetry.hpp"
#include <iostream>

int main() {
  core::ThreadSafeQueue<processing::ReceivedTelemetry> ingress(64);
  core::ThreadSafeQueue<core::TelemetryData> viz(64), log(64);
  processing::TelemetryProcessor proc(ingress, viz, log);
  proc.start();

  auto push = [&ingress](std::uint64_t packet_id, std::uint64_t send_ts_ns, std::uint64_t recv_ts_ns) {
    processing::ReceivedTelemetry rt;
    rt.data.packet_id = packet_id;
    rt.data.timestamp_ns = send_ts_ns;
    rt.receive_timestamp_ns = recv_ts_ns;
    ingress.push(rt);
  };

  push(1, 100, 102);
  push(2, 200, 203);
  push(4, 400, 405);  // 3 dropped
  push(5, 500, 502);
  ingress.shutdown();
  proc.join();

  auto s = proc.get_stats();
  if (s.total_packets != 4 || s.dropped_packets != 1) {
    std::cerr << "FAIL: total=" << s.total_packets << " dropped=" << s.dropped_packets << " (expected 4, 1)\n";
    return 1;
  }
  std::cout << "PASS: packet loss detection (total=4, dropped=1)\n";
  return 0;
}
