# Reuse the existing mailbox runtime without importing the root test project.
include_guard(GLOBAL)
include(${CMAKE_CURRENT_LIST_DIR}/mbedtls_host.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/shared_sources.cmake)
set(FALAFEL_REPO "${CMAKE_CURRENT_LIST_DIR}/..")
add_library(simulator_messaging STATIC
    ${FALAFEL_PERSISTENCE_SOURCES}
    ${FALAFEL_REPO}/shared/network/falafel_tls.c
    ${FALAFEL_REPO}/simulator/src/messaging_controller.c
    ${FALAFEL_REPO}/simulator/src/desktop_transport.c
    ${FALAFEL_REPO}/shared/storage/falafel_mailbox_posix.c
    ${FALAFEL_REPO}/shared/storage/falafel_history_posix.c
    # Transport's unused v1/state helpers retain these link dependencies.
    ${FALAFEL_REPO}/shared/app/falafel_app.c
    ${FALAFEL_REPO}/shared/app/falafel_protocol.c)
target_include_directories(simulator_messaging PUBLIC
    ${FALAFEL_REPO}/shared/include ${FALAFEL_REPO}/simulator/src)
target_compile_features(simulator_messaging PUBLIC c_std_11)
target_compile_options(simulator_messaging PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(simulator_messaging PUBLIC MbedTLS::mbedtls MbedTLS::mbedx509 MbedTLS::mbedcrypto Threads::Threads)
