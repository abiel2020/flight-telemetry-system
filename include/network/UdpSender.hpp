#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <system_error>

namespace network {

class UdpSender {
public:
  struct Config {
    std::string host = "127.0.0.1";
    std::uint16_t port = 9000;
    int send_buffer_size = 0;   // 0 = default
    bool non_blocking = false;
  };

  explicit UdpSender(const Config& config);
  ~UdpSender();

  UdpSender(const UdpSender&) = delete;
  UdpSender& operator=(const UdpSender&) = delete;
  UdpSender(UdpSender&&) = delete;
  UdpSender& operator=(UdpSender&&) = delete;

  /** Returns number of bytes sent, or throws on error. */
  std::size_t send(const void* buffer, std::size_t size);

private:
  int fd_{-1};
};

}  // namespace network
