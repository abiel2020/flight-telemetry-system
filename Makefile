# Fallback build without CMake (macOS/Linux with clang++/g++)
# Requires: C++20 compiler (clang++ from Xcode CLI tools works)
CXX ?= clang++
CXXFLAGS = -std=c++20 -Wall -Wextra -I include
LDFLAGS =

SRC = src/UdpSender.cpp src/UdpReceiver.cpp src/SensorSimulator.cpp \
      src/Receiver.cpp src/TelemetryProcessor.cpp src/LogFileHeader.cpp \
      src/Logger.cpp src/ReplayEngine.cpp src/ConsoleVisualizer.cpp

MAIN = src/main.cpp
OBJ = $(SRC:.cpp=.o) main.o

.PHONY: all clean run test

all: flight_telemetry_main

flight_telemetry_main: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDFLAGS)

main.o: $(MAIN)
	$(CXX) $(CXXFLAGS) -c $(MAIN) -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) flight_telemetry_main test_queue test_serialization

run: flight_telemetry_main
	./flight_telemetry_main

# Quick tests (header-only units)
test: test_queue test_serialization
	./test_queue && ./test_serialization && echo "Tests OK"

test_queue: tests/test_queue.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

test_serialization: tests/test_telemetry_serialization.cpp
	$(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
