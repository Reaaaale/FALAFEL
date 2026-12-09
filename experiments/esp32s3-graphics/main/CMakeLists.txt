set(repo "${CMAKE_CURRENT_LIST_DIR}/../../..")
set(sprite_root "${repo}/simulator/assets/falafel_sprites/falafel_sprites")
set(rotation "${CMAKE_CURRENT_BINARY_DIR}/falafel_rotation.c")
set(FALAFEL_ASSET_PYTHON "${PYTHON}" CACHE FILEPATH "Python with S3 asset requirements installed")
set(sprites)
foreach(outfit taxi cuoco promemoria)
    foreach(index RANGE 0 23)
        if(index LESS 10)
            set(frame "0${index}")
        else()
            set(frame "${index}")
        endif()
        list(APPEND sprites "${sprite_root}/${outfit}/frame_${frame}.png")
    endforeach()
endforeach()
idf_component_register(SRCS "main.c" "graphics_gui.c" "graphics_display.c" "graphics_display_policy.c"
    "${repo}/shared/gui/falafel_home.c" "${repo}/shared/gui/falafel_theme.c" "${rotation}"
    INCLUDE_DIRS "." "${repo}/shared/include" "${repo}/shared/gui"
    REQUIRES esp_psram esp_timer esp_lcd esp_hw_support)
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    FALAFEL_GRAPHICS_INTERNAL_DRAW_BUFFERS=$<BOOL:${FALAFEL_INTERNAL_DRAW_BUFFERS}>)
add_custom_command(OUTPUT "${rotation}"
    COMMAND "${FALAFEL_ASSET_PYTHON}" "${CMAKE_CURRENT_LIST_DIR}/../tools/embed_assets.py" "${sprite_root}" "${rotation}"
    DEPENDS ${sprites} "${CMAKE_CURRENT_LIST_DIR}/../tools/embed_assets.py"
        "${repo}/shared/gui/falafel_gui_internal.h"
        "${CMAKE_CURRENT_LIST_DIR}/graphics_layout.h"
    VERBATIM)
