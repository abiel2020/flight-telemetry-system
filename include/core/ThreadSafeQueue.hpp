#pragma once

#include <condition_variable>
#include <mutex>
#include <queue>
#include <optional>

namespace core {

template <typename T>
class ThreadSafeQueue {
public:
  explicit ThreadSafeQueue(std::size_t capacity) : capacity_(capacity) {}

  ThreadSafeQueue(const ThreadSafeQueue&) = delete;
  ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

  void push(const T& value) {
    std::unique_lock lock(mutex_);
    not_full_.wait(lock, [this] { return shutdown_ || queue_.size() < capacity_; });
    if (shutdown_) return;
    queue_.push(value);
    not_empty_.notify_one();
  }

  bool pop(T& value) {
    std::unique_lock lock(mutex_);
    not_empty_.wait(lock, [this] { return shutdown_ || !queue_.empty(); });
    if (shutdown_ && queue_.empty()) return false;
    if (queue_.empty()) return false;
    value = std::move(queue_.front());
    queue_.pop();
    not_full_.notify_one();
    return true;
  }

  void shutdown() {
    {
      std::lock_guard lock(mutex_);
      shutdown_ = true;
    }
    not_full_.notify_all();
    not_empty_.notify_all();
  }

  bool is_shutdown() const {
    std::lock_guard lock(mutex_);
    return shutdown_;
  }

private:
  mutable std::mutex mutex_;
  std::condition_variable not_full_;
  std::condition_variable not_empty_;
  std::queue<T> queue_;
  std::size_t capacity_;
  bool shutdown_{false};
};

}  // namespace core
