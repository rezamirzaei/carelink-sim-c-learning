# Test executables
add_executable(test_sha256 test_sha256.c)
target_link_libraries(test_sha256 PRIVATE carelink_core)
add_test(NAME test_sha256 COMMAND test_sha256)

add_executable(test_hkdf test_hkdf.c)
target_link_libraries(test_hkdf PRIVATE carelink_core)
add_test(NAME test_hkdf COMMAND test_hkdf)

add_executable(test_scheduler test_scheduler.c)
target_link_libraries(test_scheduler PRIVATE carelink_core)
add_test(NAME test_scheduler COMMAND test_scheduler)

add_executable(test_secure_channel test_secure_channel.c)
target_link_libraries(test_secure_channel PRIVATE carelink_core)
add_test(NAME test_secure_channel COMMAND test_secure_channel)
