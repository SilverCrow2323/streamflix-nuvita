cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK=/path/to/vitasdk.")
endif()

include("$ENV{VITASDK}/share/vita.cmake")

project(streamflix_nuvita C)

set(VITA_APP_NAME "Streamflix NuVita")
set(VITA_TITLEID "STFN00001")
set(VITA_VERSION "00.01")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_executable(${PROJECT_NAME}.elf
    src/main.c
    src/app.c
    src/ui/home.c
    src/catalog/catalog.c
    src/providers/provider_registry.c
)

target_include_directories(${PROJECT_NAME}.elf PRIVATE include)

target_compile_options(${PROJECT_NAME}.elf PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(${PROJECT_NAME}.elf PRIVATE
    vita2d
    SceCtrl_stub
    SceDisplay_stub
    SceGxm_stub
    SceSysmodule_stub
    SceLibKernel_stub
    SceAppMgr_stub
    SceCommonDialog_stub
    ScePgf_stub
    m
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME}.elf)
