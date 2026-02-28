cmake_minimum_required(VERSION 3.16)
project(flight-telemetry-system VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings and sanitizers
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra -Wpedantic")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

option(ENABLE_ASAN "Enable Address Sanitizer" OFF)
option(ENABLE_TSAN "Enable Thread Sanitizer" OFF)
option(ENABLE_UBSAN "Enable Undefined Behavior Sanitizer" OFF)

if(ENABLE_ASAN)
  add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address)
endif()
if(ENABLE_TSAN)
  add_compile_options(-fsanitize=thread)
  add_link_options(-fsanitize=thread)
endif()
if(ENABLE_UBSAN)
  add_compile_options(-fsanitize=undefined)
  add_link_options(-fsanitize=undefined)
endif()

# Platform: POSIX sockets
if(UNIX AND NOT APPLE)
  set(PLATFORM_LIBS pthread)
elseif(APPLE)
  set(PLATFORM_LIBS "")
endif()

# Main library (impl in src where needed)
add_library(flight_telemetry STATIC
  src/UdpSender.cpp
  src/UdpReceiver.cpp
  src/SensorSimulator.cpp
  src/Receiver.cpp
  src/TelemetryProcessor.cpp
  src/LogFileHeader.cpp
  src/Logger.cpp
  src/ReplayEngine.cpp
  src/ConsoleVisualizer.cpp
)
target_include_directories(flight_telemetry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(flight_telemetry PUBLIC ${PLATFORM_LIBS})

# Main executable
add_executable(flight_telemetry_main src/main.cpp)
target_link_libraries(flight_telemetry_main PRIVATE flight_telemetry)

# Unit tests
add_executable(test_queue tests/test_queue.cpp)
target_link_libraries(test_queue PRIVATE flight_telemetry)

add_executable(test_telemetry_serialization tests/test_telemetry_serialization.cpp)
target_link_libraries(test_telemetry_serialization PRIVATE flight_telemetry)

add_executable(test_packet_loss tests/test_packet_loss.cpp)
target_link_libraries(test_packet_loss PRIVATE flight_telemetry)

# Integration test
add_executable(test_integration tests/test_integration.cpp)
target_link_libraries(test_integration PRIVATE flight_telemetry)

# Enable testing
enable_testing()
add_test(NAME test_queue COMMAND test_queue)
add_test(NAME test_telemetry_serialization COMMAND test_telemetry_serialization)
add_test(NAME test_packet_loss COMMAND test_packet_loss)
add_test(NAME test_integration COMMAND test_integration TIMEOUT 30)
