# Only the pinned host archive is shared. Each caller sets its own lv_conf.h,
# rendering options, optimization and platform links before/after this include.
include_guard(GLOBAL)
include(FetchContent)
FetchContent_Declare(lvgl
    URL https://github.com/lvgl/lvgl/archive/refs/tags/v9.4.0.tar.gz
    URL_HASH SHA256=932c864de98431b38c5758a87f1de12bbee7b76943b8312bcf13d2f29ac14627
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(lvgl)
