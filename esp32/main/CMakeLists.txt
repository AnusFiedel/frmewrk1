set(FRMEWRK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

idf_component_register(
    SRCS
        "esp32_main.c"
        "${FRMEWRK_ROOT}/src/frame.c"
        "${FRMEWRK_ROOT}/src/mac_l2.c"
    INCLUDE_DIRS
        "include"
        "${FRMEWRK_ROOT}/include"
    REQUIRES
        driver
        esp_timer
)
