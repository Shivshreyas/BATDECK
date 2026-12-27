cmake_minimum_required(VERSION 3.20)
project(tessera_native LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
add_library(standalone_checks OBJECT standalone.cpp)
target_include_directories(standalone_checks PRIVATE ../../main)
set(CMAKE_C_STANDARD 11)
get_filename_component(ROOT "../.." ABSOLUTE)
set(LVGL "${ROOT}/managed_components/lvgl__lvgl")
if(NOT EXISTS "${LVGL}/src")
  message(FATAL_ERROR "managed_components/ is missing. Build the firmware once (idf.py -B build/idf6 build) so ESP-IDF downloads LVGL and cJSON.")
endif()
file(GLOB_RECURSE LV_SOURCES "${LVGL}/src/*.c")
add_library(lvgl_native STATIC ${LV_SOURCES})
target_include_directories(lvgl_native PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${LVGL}" "${LVGL}/include")
target_compile_definitions(lvgl_native PUBLIC LV_CONF_INCLUDE_SIMPLE=1 LV_USE_LZ4_INTERNAL=1)
add_executable(test_ui test_ui.cpp "${ROOT}/main/deck_model.c" "${ROOT}/main/deck_images.cpp"
  "${ROOT}/managed_components/espressif__cjson/cJSON/cJSON.c" "${ROOT}/main/ui/ui.cpp"
  "${ROOT}/main/ui/fonts/deck_satoshi_16.c"
  "${ROOT}/main/ui/fonts/deck_satoshi_bold_30.c"
  "${ROOT}/main/ui/fonts/deck_mono_40.c"
  "${ROOT}/main/ui/fonts/deck_mono_72.c"
  "${ROOT}/main/ui/fonts/deck_lucide_60.c" "${ROOT}/main/ui/fonts/fq_dejavu_16.c"
  "${ROOT}/main/ui/fonts/fq_dejavu_20.c" "${ROOT}/main/ui/fonts/fq_dejavu_24.c"
  "${ROOT}/main/ui/fonts/fq_dejavu_28.c" "${ROOT}/main/ui/fonts/fq_dejavu_bold_20.c"
  "${ROOT}/main/ui/fonts/fq_dejavu_bold_24.c" "${ROOT}/main/ui/fonts/fq_dejavu_bold_28.c" "${ROOT}/main/ui/fonts/fq_dejavu_bold_40.c"
  "${ROOT}/main/ui/fonts/cc_assets.c"
  "${ROOT}/main/ui/fonts/cc_b11.c"
  "${ROOT}/main/ui/fonts/cc_b12.c"
  "${ROOT}/main/ui/fonts/cc_b13.c"
  "${ROOT}/main/ui/fonts/cc_b15.c"
  "${ROOT}/main/ui/fonts/cc_b17.c"
  "${ROOT}/main/ui/fonts/cc_b19.c"
  "${ROOT}/main/ui/fonts/cc_b24.c"
  "${ROOT}/main/ui/fonts/cc_b28.c"
  "${ROOT}/main/ui/fonts/cc_b31.c"
  "${ROOT}/main/ui/fonts/cc_mono73.c"
  "${ROOT}/main/ui/fonts/cc_r10.c"
  "${ROOT}/main/ui/fonts/cc_r11.c"
  "${ROOT}/main/ui/fonts/cc_r12.c"
  "${ROOT}/main/ui/fonts/cc_r15.c"
  "${ROOT}/main/ui/fonts/cc_r17.c")
target_include_directories(test_ui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${ROOT}/main"
  "${ROOT}/managed_components/espressif__cjson/cJSON")
target_link_libraries(test_ui PRIVATE lvgl_native)
target_compile_options(test_ui PRIVATE -UNDEBUG)
# cJSON gets the firmware's nesting limit, so test_ui checks the depth the panel really accepts.
file(STRINGS "${ROOT}/sdkconfig.defaults" CJSON_LIMIT_LINE REGEX "^CONFIG_CJSON_NESTING_LIMIT=")
if(NOT CJSON_LIMIT_LINE)
  message(FATAL_ERROR "sdkconfig.defaults must set CONFIG_CJSON_NESTING_LIMIT")
endif()
string(REGEX REPLACE "^CONFIG_CJSON_NESTING_LIMIT=" "" CJSON_LIMIT "${CJSON_LIMIT_LINE}")
target_compile_definitions(test_ui PRIVATE CJSON_NESTING_LIMIT=${CJSON_LIMIT})

# Draws screens for tools/render_screens.py; not part of the tests.
get_target_property(UI_SOURCES test_ui SOURCES)
list(REMOVE_ITEM UI_SOURCES test_ui.cpp)
add_executable(render_screens render_screens.cpp ${UI_SOURCES})
target_include_directories(render_screens PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${ROOT}/main"
  "${ROOT}/managed_components/espressif__cjson/cJSON")
target_link_libraries(render_screens PRIVATE lvgl_native)
target_compile_definitions(render_screens PRIVATE CONFIG_TESSERA_BOARD_P4_WAVESHARE43=1 CONFIG_TESSERA_UI_COMPACT_12=1
  CJSON_NESTING_LIMIT=${CJSON_LIMIT})
# Plays the panel for tests/cache_bench.py; not part of the tests.
add_executable(cache_bench cache_bench.cpp ${UI_SOURCES})
target_include_directories(cache_bench PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${ROOT}/main"
  "${ROOT}/managed_components/espressif__cjson/cJSON")
target_link_libraries(cache_bench PRIVATE lvgl_native)
