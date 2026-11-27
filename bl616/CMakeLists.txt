cmake_minimum_required(VERSION 3.15)

find_package(bouffalo_sdk REQUIRED HINTS $ENV{BL_SDK_BASE})

set(FRMEWRK_ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
sdk_add_include_directories(
    "${CMAKE_CURRENT_LIST_DIR}/include"
    "${FRMEWRK_ROOT}/include"
)
sdk_set_main_file(main.c)

project(frmewrk1_bl616)

target_sources(app PRIVATE
    "${FRMEWRK_ROOT}/src/frame.c"
    "${FRMEWRK_ROOT}/src/mac_l2.c"
)
