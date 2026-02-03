/*
 * =============================================================================
 * CARELINK SIMULATOR - PROJECT OVERVIEW AND MINDSET
 * =============================================================================
 *
 * WHAT IS THIS PROJECT?
 * ---------------------
 * This is a simulator for a medical device communication system (like a pacemaker
 * or insulin pump) that communicates wirelessly with a server/phone.
 *
 * The simulator models:
 * 1. A medical DEVICE (wearable) that monitors health and sends data
 * 2. A SERVER (phone/cloud) that receives data and sends commands
 * 3. A WIRELESS LINK between them (with packet loss, latency, etc.)
 * 4. SECURITY (encryption, authentication) to protect the communication
 * 5. POWER MANAGEMENT (battery simulation)
 * 6. An RTOS (Real-Time Operating System) scheduler for running tasks
 *
 * WHY PURE C?
 * -----------
 * - Medical devices often use microcontrollers with limited resources
 * - C compiles to smaller, faster code than C++
 * - C is more predictable (no hidden constructors, exceptions, etc.)
 * - Easier to verify and certify for medical use
 *
 * ARCHITECTURE LAYERS (bottom to top):
 * ------------------------------------
 *
 *   ┌─────────────────────────────────────┐
 *   │           USER INTERFACE            │  <- ImGui window (main.cpp)
 *   ├─────────────────────────────────────┤
 *   │            SIMULATOR                │  <- Ties everything together
 *   ├─────────────────────────────────────┤
 *   │      DEVICE      │     SERVER       │  <- Application logic
 *   ├─────────────────────────────────────┤
 *   │          WIRELESS LINK              │  <- Radio simulation
 *   ├─────────────────────────────────────┤
 *   │        SECURE CHANNEL               │  <- Encryption/Authentication
 *   ├─────────────────────────────────────┤
 *   │    CRYPTO (SHA256, HMAC, HKDF)      │  <- Cryptographic primitives
 *   ├─────────────────────────────────────┤
 *   │    RTOS SCHEDULER │ POWER TRACKER   │  <- System services
 *   ├─────────────────────────────────────┤
 *   │     CORE (time, strings, logging)   │  <- Basic utilities
 *   └─────────────────────────────────────┘
 *
 * HOW DATA FLOWS:
 * ---------------
 * 1. Device wakes up periodically (controlled by scheduler)
 * 2. Device reads sensor data (simulated)
 * 3. Device encrypts data and creates authentication tag
 * 4. Device sends packet over wireless link
 * 5. Link adds latency and may drop packet (simulates real radio)
 * 6. Server receives packet, verifies authentication
 * 7. Server processes data, may send commands back
 *
 * FILE ORGANIZATION:
 * ------------------
 * src/carelink/
 *   core/       - Basic utilities (time, strings, logging)
 *   crypto/     - Cryptographic functions (SHA256, HMAC, HKDF)
 *   power/      - Battery and power simulation
 *   rtos/       - Task scheduler (like a mini operating system)
 *   wireless/   - Radio link simulation and packets
 *   device/     - Medical device logic
 *   sim/        - Main simulator that combines everything
 *
 * app/
 *   main.cpp    - GUI using ImGui library
 *
 * tests/
 *   test_*.c    - Unit tests for each component
 */
