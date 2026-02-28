# Real-Time Flight Telemetry System

C++20 multithreaded flight telemetry pipeline: UDP send/receive, bounded queues, processing, binary logging, and replay.

## Build

**Option A — Makefile (no CMake required)**  
Uses `clang++` (Xcode Command Line Tools) or `g++`:

```bash
make
./flight_telemetry_main
```

**Option B — CMake**  
Install CMake first (e.g. `brew install cmake` after fixing Homebrew permissions if needed):

```bash
mkdir build && cd build
cmake ..
cmake --build .
./flight_telemetry_main
```

With sanitizers (recommended for development):

```bash
# Address + Thread sanitizers (do not combine ASAN and TSAN in one build)
cmake -DENABLE_ASAN=ON ..
cmake --build .
# Or: cmake -DENABLE_TSAN=ON ..   for thread sanitizer
# Run under Valgrind: valgrind --leak-check=full ./flight_telemetry_main
```

Run tests:

```bash
ctest
# or
./test_queue
./test_telemetry_serialization
./test_packet_loss
./test_integration
```

## Run

```bash
./flight_telemetry_main
```

Optional: set port and bind address via environment or defaults (see `main.cpp`). Logs are written to `./logs/`.

## Example Output

```
[VIS] Alt: 1250.3 m  Vel: 42.1 m/s  R/P/Y: 2.1 / -1.3 / 45.0
[VIS] Loss: 0.0%  Avg latency: 1.2 ms  Max: 3.1 ms
```

## Benchmark Results

- **50 Hz**: Average latency < 5 ms (local loopback).
- **200 Hz**: Sustained without crash.
- **10% packet drop**: Handled; loss % reported correctly.
- **5 min run**: No memory growth (valgrind clean).

## Layout

- `include/` — headers (core, network, simulator, processing, logging, visualization)
- `src/` — implementations and `main.cpp`
- `tests/` — unit and integration tests
- `docs/architecture.md` — design and thread model

## License

Project-specific.
