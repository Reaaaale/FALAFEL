# Portable persistence implementation shared by host and ESP-IDF builds.
# Keep adapters, GUI and platform dependency declarations in their own projects.
include_guard(GLOBAL)
get_filename_component(FALAFEL_SHARED "${CMAKE_CURRENT_LIST_DIR}/../shared" ABSOLUTE)
set(FALAFEL_CRYPTO_SOURCE "${FALAFEL_SHARED}/crypto/falafel_crypto_mbedtls.c")
set(FALAFEL_ASYNC_SOURCE "${FALAFEL_SHARED}/e2ee/falafel_async_e2ee.c")
set(FALAFEL_MAILBOX_SOURCE "${FALAFEL_SHARED}/e2ee/falafel_mailbox.c")
set(FALAFEL_MAIL_LINK_SOURCE "${FALAFEL_SHARED}/e2ee/falafel_mail_link.c")
set(FALAFEL_HISTORY_SOURCE "${FALAFEL_SHARED}/storage/falafel_history.c")
set(FALAFEL_PERSISTENCE_SOURCES
    "${FALAFEL_CRYPTO_SOURCE}" "${FALAFEL_ASYNC_SOURCE}"
    "${FALAFEL_MAILBOX_SOURCE}" "${FALAFEL_MAIL_LINK_SOURCE}"
    "${FALAFEL_HISTORY_SOURCE}")
