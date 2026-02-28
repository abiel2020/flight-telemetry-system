#include "core/ThreadSafeQueue.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

using namespace core;

int main() {
  constexpr std::size_t capacity = 64;
  constexpr int num_producers = 4;
  constexpr int num_consumers = 4;
  constexpr int items_per_producer = 1000;

  ThreadSafeQueue<int> queue(capacity);
  std::atomic<int> produced{0};
  std::atomic<int> consumed{0};

  std::vector<std::thread> producers;
  for (int p = 0; p < num_producers; ++p) {
    producers.emplace_back([&queue, &produced] {
      for (int i = 0; i < items_per_producer; ++i) {
        queue.push(i);
        produced++;
      }
    });
  }

  std::vector<std::thread> consumers;
  for (int c = 0; c < num_consumers; ++c) {
    consumers.emplace_back([&queue, &consumed] {
      int value;
      while (queue.pop(value)) {
        consumed++;
      }
    });
  }

  for (auto& t : producers) t.join();
  queue.shutdown();
  for (auto& t : consumers) t.join();

  int expected = num_producers * items_per_producer;
  if (consumed.load() == expected && produced.load() == expected) {
    std::cout << "PASS: produced=" << produced.load() << " consumed=" << consumed.load() << "\n";
    return 0;
  }
  std::cerr << "FAIL: produced=" << produced.load() << " consumed=" << consumed.load()
            << " expected=" << expected << "\n";
  return 1;
}
