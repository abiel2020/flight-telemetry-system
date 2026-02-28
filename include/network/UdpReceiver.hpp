#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <system_error>

namespace network {

struct ReceiveResult {
  std::size_t bytes_received{0};
  std::string peer_address;
  std::uint16_t peer_port{0};
};

class UdpReceiver {
public:
  struct Config {
    std::string bind_address = "0.0.0.0";
    std::uint16_t port = 9000;
    int recv_buffer_size = 0;   // 0 = default
    bool non_blocking = false;
  };

  explicit UdpReceiver(const Config& config);
  ~UdpReceiver();

  UdpReceiver(const UdpReceiver&) = delete;
  UdpReceiver& operator=(const UdpReceiver&) = delete;
  UdpReceiver(UdpReceiver&&) = delete;
  UdpReceiver& operator=(UdpReceiver&&) = delete;

  /** Receives into buffer, returns result or nullopt if non-blocking and no data. */
  std::optional<ReceiveResult> receive(void* buffer, std::size_t max_size);

  /** Close socket (e.g. to unblock receive for shutdown). Idempotent. */
  void close();

private:
  int fd_{-1};
};

}  // namespace network
