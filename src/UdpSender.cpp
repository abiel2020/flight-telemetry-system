#include "network/UdpSender.hpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>

namespace network {

UdpSender::UdpSender(const Config& config) {
  fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd_ < 0) {
    throw std::system_error(errno, std::generic_category(), "socket");
  }
  if (config.send_buffer_size > 0) {
    int size = static_cast<int>(config.send_buffer_size);
    if (::setsockopt(fd_, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size)) < 0) {
      ::close(fd_);
      fd_ = -1;
      throw std::system_error(errno, std::generic_category(), "setsockopt SO_SNDBUF");
    }
  }
  if (config.non_blocking) {
    int flags = ::fcntl(fd_, F_GETFL, 0);
    if (flags < 0 || ::fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
      ::close(fd_);
      fd_ = -1;
      throw std::system_error(errno, std::generic_category(), "fcntl O_NONBLOCK");
    }
  }
  struct sockaddr_in addr{};
  std::memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(config.port);
  if (::inet_pton(AF_INET, config.host.c_str(), &addr.sin_addr) <= 0) {
    ::close(fd_);
    fd_ = -1;
    throw std::runtime_error("UdpSender: invalid host " + config.host);
  }
  if (::connect(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
    ::close(fd_);
    fd_ = -1;
    throw std::system_error(errno, std::generic_category(), "connect");
  }
}

UdpSender::~UdpSender() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

std::size_t UdpSender::send(const void* buffer, std::size_t size) {
  if (fd_ < 0) throw std::runtime_error("UdpSender: socket closed");
  auto n = ::send(fd_, buffer, size, 0);
  if (n < 0) {
    throw std::system_error(errno, std::generic_category(), "send");
  }
  return static_cast<std::size_t>(n);
}

}  // namespace network
