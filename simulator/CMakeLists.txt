cmake_minimum_required(VERSION 3.24)

project(falafel_simulator LANGUAGES C)


find_package(SDL2 CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
include(../cmake/simulator_messaging.cmake)
set(FALAFEL_ROTATION_SOURCE "${CMAKE_CURRENT_BINARY_DIR}/falafel_rotation.c")
set(FALAFEL_ROTATION_PNGS)
set(FALAFEL_SPRITE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../shared/assets/sprites")
foreach(outfit taxi cuoco promemoria parrucchiere tabacchino)
    foreach(frame RANGE 0 23)
        if(frame LESS 10)
            set(frame_name "0${frame}")
        else()
            set(frame_name "${frame}")
        endif()
        list(APPEND FALAFEL_ROTATION_PNGS "${FALAFEL_SPRITE_ROOT}/${outfit}/frame_${frame_name}.png")
    endforeach()
endforeach()
add_custom_command(OUTPUT "${FALAFEL_ROTATION_SOURCE}"
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/../tools/embed_simulator_asset.py"
        "${FALAFEL_SPRITE_ROOT}" "${FALAFEL_ROTATION_SOURCE}"
    DEPENDS ${FALAFEL_ROTATION_PNGS} ../tools/embed_simulator_asset.py
    VERBATIM)


set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/config/lv_conf.h"
    CACHE STRING "Falafel LVGL configuration" FORCE)
set(LV_BUILD_SET_CONFIG_OPTS OFF CACHE BOOL "Use falafel lv_conf.h" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "Do not build LVGL demos" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "Do not build LVGL examples" FORCE)

include(../cmake/lvgl_host.cmake)

# The 24-frame/280ms target needs the GUI renderer optimized even in debug
# builds. Keep symbols, assertions and sanitizer instrumentation; this changes
# no assets, cache policy or library sources. Application/transport flags stay as-is.
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(lvgl PRIVATE -O2)
endif()

# LVGL's SDL driver is part of the LVGL target, so it also needs SDL headers.
target_link_libraries(lvgl PUBLIC SDL2::SDL2)

add_executable(falafel_simulator
    src/main.c
    src/simulator_lifecycle.c
    src/trackpad_navigation.c
    ../shared/gui/falafel_navigation.c
    ../shared/gui/falafel_gui.c
    "${FALAFEL_ROTATION_SOURCE}"
    src/ui_smoke.c
    src/menu_button.c
    src/ui_platform.c
    ../shared/gui/falafel_router.c
    ../shared/gui/falafel_settings.c
    ../shared/gui/falafel_ui_backend.c
    ../shared/gui/falafel_games.c
    ../shared/gui/falafel_sudoku_layout.c
    ../shared/games/falafel_sudoku.c
    ../shared/games/falafel_sudoku_puzzles.c
    ../shared/games/falafel_sudoku_stats.c
    ../shared/ui/falafel_preferences.c
    ../shared/ui/falafel_preferences_codec.c
    ../shared/ui/falafel_ui_storage_slot.c
    src/ui_navigation.c
    ../shared/gui/falafel_theme.c
    ../shared/gui/falafel_status_bar.c
    ../shared/gui/falafel_home.c
    ../shared/gui/falafel_messages.c
    ../shared/gui/falafel_composer.c
)

target_include_directories(falafel_simulator PRIVATE
    ../shared/include
    config
    ../shared/gui
)

target_compile_features(falafel_simulator PRIVATE c_std_11)
target_compile_options(falafel_simulator PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(falafel_simulator PRIVATE
    simulator_messaging
    lvgl::lvgl
    SDL2::SDL2
    Threads::Threads
)

# Instrumented PNG decoding is not a release-performance measurement.
# Keep the normal GUI heartbeat bound strict; only sanitizer smoke timing differs.
if(CMAKE_C_FLAGS MATCHES "-fsanitize")
    target_compile_definitions(falafel_simulator PRIVATE FALAFEL_GUI_HEARTBEAT_LIMIT_MS=600)
endif()

enable_testing()
add_executable(test_sdl_render_lifecycle ../test/test_sdl_render_lifecycle.c)
target_link_libraries(test_sdl_render_lifecycle PRIVATE SDL2::SDL2)
target_compile_options(test_sdl_render_lifecycle PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME sdl_render_lifecycle COMMAND test_sdl_render_lifecycle)
set_tests_properties(sdl_render_lifecycle PROPERTIES TIMEOUT 10
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
add_executable(test_simulator_shutdown ../test/test_simulator_shutdown.c src/simulator_lifecycle.c)
target_include_directories(test_simulator_shutdown PRIVATE src)
target_link_libraries(test_simulator_shutdown PRIVATE lvgl::lvgl SDL2::SDL2)
target_compile_options(test_simulator_shutdown PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME simulator_shutdown_lifecycle COMMAND test_simulator_shutdown)
set_tests_properties(simulator_shutdown_lifecycle PROPERTIES TIMEOUT 10
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
add_test(NAME circular_gui_smoke COMMAND falafel_simulator --device 41 --peer 42
    --ui-smoke-test)
set_tests_properties(circular_gui_smoke PROPERTIES TIMEOUT 40
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
foreach(diameter 320 466 480)
    add_test(NAME circular_navigation_${diameter} COMMAND falafel_simulator
        --device 41 --peer 42 --ui-navigation-test --display-size ${diameter})
    set_tests_properties(circular_navigation_${diameter} PROPERTIES
        TIMEOUT 20 ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endforeach()


# Reuse the explicit fixture provisioner; the simulator never provisions keys.
add_executable(falafel_mailbox_fixture ../experiments/desktop-mailbox/mailbox_peer.c)
target_link_libraries(falafel_mailbox_fixture PRIVATE simulator_messaging)
add_executable(messaging_probe ../test/messaging_probe.c)
target_link_libraries(messaging_probe PRIVATE simulator_messaging)
target_compile_options(messaging_probe PRIVATE -UNDEBUG -Wall -Wextra -Werror)
add_executable(test_history ../test/test_history.c)
target_link_libraries(test_history PRIVATE simulator_messaging)
target_compile_options(test_history PRIVATE -UNDEBUG -Wall -Wextra -Werror)
add_test(NAME encrypted_history COMMAND test_history)
set_tests_properties(encrypted_history PROPERTIES TIMEOUT 90)
add_test(NAME messaging_controller_integration COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_simulator_messaging.py
    $<TARGET_FILE:falafel_simulator> $<TARGET_FILE:falafel_mailbox_fixture>
    $<TARGET_FILE:messaging_probe> controller)
add_test(NAME simulator_e2ee_integration COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/../test/test_simulator_messaging.py
    $<TARGET_FILE:falafel_simulator> $<TARGET_FILE:falafel_mailbox_fixture>
    $<TARGET_FILE:messaging_probe> gui)
set_tests_properties(messaging_controller_integration simulator_e2ee_integration
    PROPERTIES TIMEOUT 90 RUN_SERIAL TRUE)
# Match the other headless GUI tests. Unset video/renderer selection otherwise
# auto-loads offscreen EGL/OpenGL on Ubuntu's display-less runner. That backend
# reports external allocations after SDL teardown; keep LSan fully enabled and
# test the real SDL software renderer explicitly. Interactive defaults stay native.
set_tests_properties(simulator_e2ee_integration PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

add_executable(test_sudoku "${CMAKE_CURRENT_SOURCE_DIR}/../shared/gui/falafel_sudoku_layout.c" "${CMAKE_CURRENT_SOURCE_DIR}/../test/test_sudoku.c" "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku_puzzles.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku_stats.c")
target_include_directories(test_sudoku PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")
target_compile_options(test_sudoku PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME sudoku_logic COMMAND test_sudoku)
set_tests_properties(sudoku_logic PROPERTIES TIMEOUT 20)

add_executable(test_ui_preferences "${CMAKE_CURRENT_SOURCE_DIR}/../test/test_ui_preferences.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/ui/falafel_preferences.c" "${CMAKE_CURRENT_SOURCE_DIR}/../shared/ui/falafel_preferences_codec.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/ui/falafel_ui_storage_slot.c" "${CMAKE_CURRENT_SOURCE_DIR}/../shared/gui/falafel_ui_backend.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku_puzzles.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/games/falafel_sudoku_stats.c")
target_include_directories(test_ui_preferences PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../shared/include")
target_compile_options(test_ui_preferences PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME ui_preferences COMMAND test_ui_preferences)
set_tests_properties(ui_preferences PROPERTIES TIMEOUT 20)

add_executable(ui_platform_probe ../test/ui_platform_probe.c src/ui_platform.c
    ../shared/ui/falafel_preferences.c ../shared/ui/falafel_preferences_codec.c
    ../shared/ui/falafel_ui_storage_slot.c ../shared/gui/falafel_ui_backend.c
    ../shared/games/falafel_sudoku.c
    ../shared/games/falafel_sudoku_puzzles.c
    ../shared/games/falafel_sudoku_stats.c)
target_include_directories(ui_platform_probe PRIVATE ../shared/include src)
target_link_libraries(ui_platform_probe PRIVATE Threads::Threads)
target_compile_options(ui_platform_probe PRIVATE -Wall -Wextra -Werror -UNDEBUG)
add_test(NAME ui_file_persistence COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_CURRENT_SOURCE_DIR}/../test/test_ui_platform.py" $<TARGET_FILE:ui_platform_probe>)
set_tests_properties(ui_file_persistence PROPERTIES TIMEOUT 30)

add_test(NAME sudoku_catalog_audit COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/../tools/verify_sudoku_catalog.py")
set_tests_properties(sudoku_catalog_audit PROPERTIES TIMEOUT 20)
