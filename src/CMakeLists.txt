add_library(
        carelink_core
        carelink/core/log.c
        carelink/crypto/hkdf_sha256.c
        carelink/crypto/hmac_sha256.c
        carelink/crypto/sha256.c
        carelink/device/device.c
        carelink/device/server.c
        carelink/power/power_tracker.c
        carelink/rtos/scheduler.c
        carelink/sim/simulator.c
        carelink/wireless/link.c
        carelink/wireless/secure_channel.c
)

target_compile_features(carelink_core PUBLIC c_std_11)
target_include_directories(carelink_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if (MSVC)
    target_compile_options(carelink_core PRIVATE /W4)
else ()
    target_compile_options(carelink_core PRIVATE -Wall -Wextra -Wpedantic)
endif ()
