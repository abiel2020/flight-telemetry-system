#include "network/UdpReceiver.hpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>

namespace network {

UdpReceiver::UdpReceiver(const Config& config) {
  fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd_ < 0) {
    throw std::system_error(errno, std::generic_category(), "socket");
  }
  int reuse = 1;
  if (::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
    ::close(fd_);
    fd_ = -1;
    throw std::system_error(errno, std::generic_category(), "setsockopt SO_REUSEADDR");
  }
  if (config.recv_buffer_size > 0) {
    int size = static_cast<int>(config.recv_buffer_size);
    if (::setsockopt(fd_, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size)) < 0) {
      ::close(fd_);
      fd_ = -1;
      throw std::system_error(errno, std::generic_category(), "setsockopt SO_RCVBUF");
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
  if (::inet_pton(AF_INET, config.bind_address.c_str(), &addr.sin_addr) <= 0) {
    ::close(fd_);
    fd_ = -1;
    throw std::runtime_error("UdpReceiver: invalid bind address " + config.bind_address);
  }
  if (::bind(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
    ::close(fd_);
    fd_ = -1;
    throw std::system_error(errno, std::generic_category(), "bind");
  }
}

UdpReceiver::~UdpReceiver() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

void UdpReceiver::close() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

std::optional<ReceiveResult> UdpReceiver::receive(void* buffer, std::size_t max_size) {
  if (fd_ < 0) return std::nullopt;
  struct sockaddr_in peer{};
  socklen_t peer_len = sizeof(peer);
  std::memset(&peer, 0, sizeof(peer));
  auto n = ::recvfrom(fd_, buffer, max_size, 0,
                     reinterpret_cast<struct sockaddr*>(&peer), &peer_len);
  if (n < 0) {
    if (errno == EAGAIN || errno == EWOULDBLOCK) return std::nullopt;
    throw std::system_error(errno, std::generic_category(), "recvfrom");
  }
  ReceiveResult result;
  result.bytes_received = static_cast<std::size_t>(n);
  char addr_buf[INET_ADDRSTRLEN];
  if (::inet_ntop(AF_INET, &peer.sin_addr, addr_buf, sizeof(addr_buf)) != nullptr) {
    result.peer_address = addr_buf;
  }
  result.peer_port = ntohs(peer.sin_port);
  return result;
}

}  // namespace network
