cmake_minimum_required(VERSION 3.24)
project(falafel_graphics_host C)
include(FetchContent)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(FALAFEL_ASSET_PYTHON "${Python3_EXECUTABLE}" CACHE FILEPATH "Python with S3 asset requirements installed")
option(FALAFEL_ENABLE_SANITIZERS "Enable ASan/UBSan" OFF)
if(FALAFEL_ENABLE_SANITIZERS)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h" CACHE STRING "" FORCE)
set(LV_BUILD_SET_CONFIG_OPTS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(lvgl
    URL https://github.com/lvgl/lvgl/archive/refs/tags/v9.4.0.tar.gz
    URL_HASH SHA256=932c864de98431b38c5758a87f1de12bbee7b76943b8312bcf13d2f29ac14627)
FetchContent_MakeAvailable(lvgl)
target_compile_options(lvgl PRIVATE -O2)
set(repo "${CMAKE_CURRENT_SOURCE_DIR}/../../..")
set(root "${repo}/simulator/assets/falafel_sprites/falafel_sprites")
file(GLOB_RECURSE sprites CONFIGURE_DEPENDS "${root}/*.png")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/rotation.c"
    COMMAND "${FALAFEL_ASSET_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/embed_assets.py"
        "${root}" "${CMAKE_CURRENT_BINARY_DIR}/rotation.c"
    DEPENDS ${sprites} "${CMAKE_CURRENT_SOURCE_DIR}/../tools/embed_assets.py"
        "${repo}/shared/gui/falafel_gui_internal.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/../main/graphics_layout.h" VERBATIM)
add_executable(graphics_test test_graphics.c ../main/graphics_gui.c ../main/graphics_display_policy.c
    "${repo}/shared/gui/falafel_home.c" "${repo}/shared/gui/falafel_theme.c"
    "${CMAKE_CURRENT_BINARY_DIR}/rotation.c")
target_include_directories(graphics_test PRIVATE ../main "${repo}/shared/gui" "${repo}/shared/include")
target_link_libraries(graphics_test PRIVATE lvgl::lvgl m)
target_compile_options(graphics_test PRIVATE -Wall -Wextra -Werror -UNDEBUG)
enable_testing()
add_test(NAME graphics_rgb565_touch COMMAND graphics_test)
set_tests_properties(graphics_rgb565_touch PROPERTIES TIMEOUT 60)
add_executable(display_policy_test test_display_policy.c ../main/graphics_display_policy.c)
target_include_directories(display_policy_test PRIVATE ../main)
target_link_libraries(display_policy_test PRIVATE lvgl::lvgl m)
target_compile_options(display_policy_test PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME display_buffer_policy COMMAND display_policy_test)
set_tests_properties(display_buffer_policy PROPERTIES TIMEOUT 10)
