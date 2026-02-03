# CareLink Embedded Simulator (Pure C)

This project is a **Pure C** simulator for a medical device communication system. It demonstrates embedded firmware programming concepts, including RTOS scheduling, wireless communication, security, and power management, all running within a desktop simulation environment.

## 🎯 Mindset

The primary goal of this rewrite is to demonstrate **embedded C best practices**:
- **Pure C (C11)**: Targeted for microcontrollers where C++ might be too heavy or forbidden.
- **Static Allocation**: Everything uses fixed-size buffers (`FixedString`, `RingBuffer`). No `malloc/free` during runtime to prevent fragmentation and memory leaks.
- **Deterministic**: Predictable execution flow and memory usage.
- **Portability**: The core logic (`src/carelink/`) is platform-agnostic and could theoretically run on bare metal.

## 🏗 Architecture

The simulator mimics a real embedded system stack:

### Layer 1: Core & Utilities
- **`sim_time.h`**: Time represented as 64-bit microseconds (prevents overflow for thousands of years).
- **`fixed_string.h`**: Safe string handling with pre-allocated storage.
- **`ring_buffer.h`**: Circular buffers for queues (logs, packets) without dynamic allocation.
- **`log.h`**: Ring-buffer based logging system.

### Layer 2: Real-Time OS (RTOS)
- **`scheduler.h`**: A cooperative task scheduler handling task states (READY, SLEEPING, WAITING).
- **Callback-based**: Tasks are C functions that run and return a "wake up delay" (replacing C++ coroutines).

### Layer 3: Cryptography & Security
- **`sha256.c`**: SHA-256 hash algorithm implementation.
- **`hmac_sha256.c`**: HMAC for message authentication (RFC 2104).
- **`hkdf_sha256.c`**: HKDF for session key derivation (RFC 5869).
- **`constant_time.h`**: Constant-time memory comparison to prevent timing attacks.

### Layer 4: Wireless Link
- **`packet.h`**: Data structures for Advertisements, Connect Requests, and Encrypted Data.
- **`link.c`**: Simulates an unreliable radio channel (packet loss, latency, jitter).
- **`secure_channel.c`**: Helper functions for generating tag and deriving keys.

### Layer 5: Application Logic
- **`device.c`**: State machine for the medical device (Advertise -> Handshake -> Connected). Reads "sensors" and sends telemetry/alerts.
- **`server.c`**: State machine for the receiver/phone. Listens for advertisements and connects.
- **`power_tracker.c`**: Simulates battery drain (mAh) and current consumption based on system state (radio TX/RX, CPU active).

## 🖥 Simulation UI

The application (`app/main.cpp`) uses **Dear ImGui** to visualize the simulator state in real-time:
- **System Time**: Current simulation time.
- **Controls**: Pause/Resume/Step simulation, Inject Events (Fall Detection, Button Press).
- **Link Quality**: Sliders to adjust Packet Loss, Latency, and Jitter on the fly.
- **Power Graph**: Real-time plot of **Peak Current** consumption and Battery %. Note: Spikes are visible when the radio transmits!
- **State Inspection**: View internal state of Device and Server (Connected? Handshake complete?).
- **RTOS Task List**: Live view of all tasks, their priority, status, and wake times.
- **Logs**: Scrolling log output from the system.

## 🛠 Build & Run

### Prerequisites
- CMake (3.24+)
- A C Compiler (GCC or Clang) and C++ Compiler (for the UI wrapper)
- Make or Ninja

### Quick Start
Use the provided script:
```bash
./run.sh
```

### Manual Build
```bash
mkdir -p build && cd build
cmake ..
make -j4
./app/carelink_ui
```

## 🧪 Testing

The project includes a suite of C unit tests to verify the core components.

Run all tests:
```bash
cd build
make
./tests/test_sha256
./tests/test_hkdf
./tests/test_scheduler
./tests/test_secure_channel
```

## 📚 Code Navigation

If you are reviewing the code, I recommend this order:
1. **`src/carelink/core/sim_time.h`**: Understand the time base.
2. **`src/carelink/rtos/scheduler.h`**: See how tasks are defined and run.
3. **`src/carelink/device/device.c`**: Examine the main device state machine.
4. **`src/carelink/sim/simulator.c`**: See how it all comes together.

Every source file contains detailed comments explaining the "WHY" behind the implementation choices.

## 📦 GitHub Repository

Suggested names for this project:
- `carelink-sim-c`
- `embedded-med-link`
- `pulse-sim-c`
- `rtos-device-sim`
