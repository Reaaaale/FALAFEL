# Portable codecs and crypto are unchanged; no POSIX adapter or GUI dependency.
include("${CMAKE_CURRENT_LIST_DIR}/../../../cmake/shared_sources.cmake")
idf_component_register(SRCS ${FALAFEL_PERSISTENCE_SOURCES}
    INCLUDE_DIRS "${FALAFEL_SHARED}/include" REQUIRES mbedtls)
target_compile_features(${COMPONENT_LIB} PUBLIC c_std_11)
