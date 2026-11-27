cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{IDF_PATH})
    message(FATAL_ERROR "Set IDF_PATH to an ESP-IDF checkout")
endif()

include("$ENV{IDF_PATH}/tools/cmake/project.cmake")
project(frmewrk1_esp32)
