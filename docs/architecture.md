# Flight Telemetry System — Architecture

## Component Diagram

```
┌─────────────────┐     UDP      ┌─────────────────┐     ┌──────────────────┐
│ SensorSimulator │─────────────►│    Receiver     │────►│ Ingress Queue    │
│  (50 Hz gen)    │   (localhost)│  (recvfrom)    │     │ (ReceivedTelemetry)
└─────────────────┘              └────────────────┘     └────────┬─────────┘
                                                                  │
                                                                  ▼
┌─────────────────┐     ┌─────────────────┐     ┌──────────────────┐
│     Logger      │◄────│ TelemetryProcessor│◄────│ (pop, latency,   │
│ (binary .ftlm)  │     │ (loss, latency)  │     │  loss, push)     │
└─────────────────┘     └────────┬────────┘     └──────────────────┘
                                  │
                                  ▼
                         ┌─────────────────┐
                         │ Visualization   │
                         │ Queue + Console │
                         └─────────────────┘
```

## Thread Model

| Thread            | Responsibility |
|-------------------|----------------|
| Sensor            | Generate telemetry at fixed rate (e.g. 50 Hz), serialize, send UDP |
| Receiver          | Block on `recvfrom`, deserialize, push to ingress queue with recv timestamp |
| Processing        | Pop ingress, compute latency/loss, push to viz + logging queues |
| Logger            | Pop logging queue, write binary log (header + TelemetryData records) |
| Visualization     | Pop viz queue, print altitude/velocity/RPY, loss %, avg/max latency |

All threads observe an `atomic<bool> running` (or equivalent shutdown). No detached threads; main joins all on shutdown.

## Data Flow

1. **TelemetryData** (packed struct) is serialized to a fixed-size binary buffer and sent over UDP.
2. **Receiver** reads into a buffer of `TelemetryData::serialized_size()`, deserializes, attaches `receive_timestamp_ns`, pushes **ReceivedTelemetry** to the bounded ingress queue.
3. **TelemetryProcessor** pops ReceivedTelemetry, computes:
   - End-to-end latency: `receive_timestamp_ns - telemetry.timestamp_ns`
   - Packet loss: gaps in `packet_id`
   - Rolling average latency (window 100), max latency
   Pushes raw **TelemetryData** to both the visualization queue and the logging queue.
4. **Logger** writes a **LogFileHeader** (magic "FTLM", version, struct_size, start/end time, endianness) then appends **TelemetryData** records. On shutdown, rewrites header with end_time_ns and flushes.
5. **ConsoleVisualizer** periodically prints altitude, velocity, roll/pitch/yaw, packet loss %, and latency stats.

## Failure Handling

- **Malformed packets**: Receiver drops frames that do not match `serialized_size()` or fail deserialize; no crash.
- **Socket errors**: Receiver catches exceptions on recv; on shutdown, socket is closed so `recvfrom` unblocks and thread exits.
- **Full queues**: Producers block on bounded queues (no busy-wait); shutdown flag allows them to exit without pushing.
- **Log write errors**: Logger checks `out` after writes and exits the run loop on failure.

## Performance

- **50 Hz**: Designed for &lt;5 ms average latency on localhost.
- **200 Hz**: Sustained without crash (larger queues/buffers if needed).
- **10% packet drop**: Simulator supports drop probability; processor reports loss % correctly.
- **5 min run**: No global state; RAII and bounded queues avoid unbounded memory growth. Run with ASan/TSan/Valgrind to confirm.
