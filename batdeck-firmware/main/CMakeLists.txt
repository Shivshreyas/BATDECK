idf_build_get_property(target IDF_TARGET)
if(target STREQUAL "esp32s3")
    set(board tessera_s3_board)
elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../sdkconfig")
    file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../sdkconfig" waveshare_selected REGEX "^CONFIG_TESSERA_BOARD_P4_WAVESHARE43=y$")
    if(waveshare_selected)
        set(board waveshare__esp32_p4_wifi6_touch_lcd_4_3)
    else()
        set(board espressif__esp32_p4_function_ev_board)
    endif()
else()
    set(board espressif__esp32_p4_function_ev_board)
endif()

idf_component_register(
    SRCS
        "main.cpp"
        "time_service.c"
        "deck_model.c"
        "deck_images.cpp"
        "ui/ui.cpp"
        "ui/fonts/deck_satoshi_16.c"
        "ui/fonts/deck_satoshi_bold_30.c"
        "ui/fonts/deck_mono_40.c"
        "ui/fonts/deck_mono_72.c"
        "ui/fonts/deck_lucide_60.c"
        "ui/fonts/fq_dejavu_16.c"
        "ui/fonts/fq_dejavu_20.c"
        "ui/fonts/fq_dejavu_24.c"
        "ui/fonts/fq_dejavu_28.c"
        "ui/fonts/fq_dejavu_bold_20.c"
        "ui/fonts/fq_dejavu_bold_24.c"
        "ui/fonts/fq_dejavu_bold_28.c"
        "ui/fonts/fq_dejavu_bold_40.c"
        "ui/fonts/cc_assets.c"
        "ui/fonts/cc_b11.c"
        "ui/fonts/cc_b12.c"
        "ui/fonts/cc_b13.c"
        "ui/fonts/cc_b15.c"
        "ui/fonts/cc_b17.c"
        "ui/fonts/cc_b19.c"
        "ui/fonts/cc_b24.c"
        "ui/fonts/cc_b28.c"
        "ui/fonts/cc_b31.c"
        "ui/fonts/cc_mono73.c"
        "ui/fonts/cc_r10.c"
        "ui/fonts/cc_r11.c"
        "ui/fonts/cc_r12.c"
        "ui/fonts/cc_r15.c"
        "ui/fonts/cc_r17.c"
    INCLUDE_DIRS
        "."
        "ui"
        "compat"
        "../managed_components/lvgl__lvgl"
    REQUIRES
        ${board}
        lvgl__lvgl
        espressif__cjson
        esp_timer
        esp_app_format
        nvs_flash
        mbedtls
        bootloader_support
        app_update
        spiffs
        esp_driver_usb_serial_jtag
        esp_driver_uart
)

