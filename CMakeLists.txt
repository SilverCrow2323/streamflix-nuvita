cmake_minimum_required(VERSION 3.16)

option(SF_BUILD_TESTS "Build host-side core tests without VitaSDK" OFF)

if(SF_BUILD_TESTS)
    project(streamflix_nuvita_tests C)

    set(CMAKE_C_STANDARD 99)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)

    enable_testing()

    find_library(JANSSON_LIBRARY NAMES jansson)
    if(NOT JANSSON_LIBRARY)
        message(FATAL_ERROR "Jansson library not found. Install the host jansson development package.")
    endif()

    add_library(streamflix_core STATIC
        src/catalog/catalog.c
        src/providers/provider_registry.c
        src/providers/streamingcommunity_adapter.c
        src/providers/extractor_adapters.c
        src/providers/iptv_presets.c
        src/providers/iptv_adapter.c
        src/providers/iptv_parser.c
    src/providers/xmltv.c
        src/providers/extractor_registry.c
        src/providers/direct_hls.c
        src/providers/dailymotion_parser.c
        src/providers/tmdb_parser.c
        src/providers/streamingcommunity_parser.c
        src/providers/streamingcommunity_inertia.c
        src/net/url_policy.c
        src/playback/yuv.c
        src/i18n.c
        third_party/vitaiptv/src/hls.c
        third_party/vitaiptv/src/tsdemux.c
        third_party/vitaiptv/src/vod.c
    )
    target_include_directories(streamflix_core PUBLIC include third_party/vitaiptv/include)
    target_link_libraries(streamflix_core PUBLIC ${JANSSON_LIBRARY})
    target_compile_options(streamflix_core PRIVATE -Wall -Wextra -Wpedantic)

    add_executable(streamflix_core_tests tests/test_core.c)
    target_link_libraries(streamflix_core_tests PRIVATE streamflix_core)
    target_compile_options(streamflix_core_tests PRIVATE -Wall -Wextra -Wpedantic)

    add_test(NAME streamflix_core_tests COMMAND streamflix_core_tests)

    add_executable(streamflix_provider_adapter_tests tests/test_provider_adapter.c)
    target_link_libraries(streamflix_provider_adapter_tests PRIVATE streamflix_core)
    target_compile_options(streamflix_provider_adapter_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME streamflix_provider_adapter_tests COMMAND streamflix_provider_adapter_tests)

    add_executable(streamflix_extractor_adapter_tests tests/test_extractor_adapter.c)
    target_link_libraries(streamflix_extractor_adapter_tests PRIVATE streamflix_core)
    target_compile_options(streamflix_extractor_adapter_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME streamflix_extractor_adapter_tests COMMAND streamflix_extractor_adapter_tests)

    add_executable(streamflix_i18n_tests tests/test_i18n.c src/i18n.c)
    target_include_directories(streamflix_i18n_tests PRIVATE include)
    target_compile_options(streamflix_i18n_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME streamflix_i18n_tests COMMAND streamflix_i18n_tests)
    return()
endif()

if(NOT DEFINED ENV{VITASDK})
    message(FATAL_ERROR "VITASDK is not set. Install VitaSDK and export VITASDK=/path/to/vitasdk.")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(
        CMAKE_TOOLCHAIN_FILE
        "$ENV{VITASDK}/share/vita.toolchain.cmake"
        CACHE FILEPATH
        "VitaSDK CMake toolchain file"
    )
endif()

project(streamflix_nuvita C)

include("$ENV{VITASDK}/share/vita.cmake")

set(VITA_APP_NAME "Streamflix NuVita")
set(VITA_TITLEID "STFN00001")
set(VITA_VERSION "00.02")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


set(SF_JANSSON_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/deps/jansson-vita" CACHE PATH
    "Prefix produced by tools/build-jansson-vita.sh")
set(SF_JANSSON_ARCHIVE "${SF_JANSSON_ROOT}/lib/libjansson.a")
if(NOT EXISTS "${SF_JANSSON_ARCHIVE}" OR
   NOT EXISTS "${SF_JANSSON_ROOT}/include/jansson.h")
    message(FATAL_ERROR
        "Missing the Vita-safe Jansson build. Run tools/build-jansson-vita.sh first.")
endif()
add_library(streamflix_jansson STATIC IMPORTED GLOBAL)
set_target_properties(streamflix_jansson PROPERTIES
    IMPORTED_LOCATION "${SF_JANSSON_ARCHIVE}"
    INTERFACE_INCLUDE_DIRECTORIES "${SF_JANSSON_ROOT}/include"
)

set(SF_LUA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/deps/lua-src" CACHE PATH
    "Pinned Lua 5.4.8 source tree")
if(NOT EXISTS "${SF_LUA_ROOT}/lua.h")
    message(FATAL_ERROR "Missing pinned Lua 5.4.8 source. Run tools/fetch-lua-vita.sh first.")
endif()

add_library(streamflix_lua STATIC
    ${SF_LUA_ROOT}/lapi.c
    ${SF_LUA_ROOT}/lcode.c
    ${SF_LUA_ROOT}/lctype.c
    ${SF_LUA_ROOT}/ldebug.c
    ${SF_LUA_ROOT}/ldo.c
    ${SF_LUA_ROOT}/ldump.c
    ${SF_LUA_ROOT}/lfunc.c
    ${SF_LUA_ROOT}/lgc.c
    ${SF_LUA_ROOT}/llex.c
    ${SF_LUA_ROOT}/lmem.c
    ${SF_LUA_ROOT}/lobject.c
    ${SF_LUA_ROOT}/lopcodes.c
    ${SF_LUA_ROOT}/lparser.c
    ${SF_LUA_ROOT}/lstate.c
    ${SF_LUA_ROOT}/lstring.c
    ${SF_LUA_ROOT}/ltable.c
    ${SF_LUA_ROOT}/ltm.c
    ${SF_LUA_ROOT}/lundump.c
    ${SF_LUA_ROOT}/lvm.c
    ${SF_LUA_ROOT}/lzio.c
    ${SF_LUA_ROOT}/lauxlib.c
    ${SF_LUA_ROOT}/lbaselib.c
    ${SF_LUA_ROOT}/lmathlib.c
    ${SF_LUA_ROOT}/lstrlib.c
    ${SF_LUA_ROOT}/ltablib.c
    ${SF_LUA_ROOT}/lutf8lib.c
)
target_include_directories(streamflix_lua PUBLIC "${SF_LUA_ROOT}")
target_compile_options(streamflix_lua PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(streamflix_lua PUBLIC m)

add_executable(${PROJECT_NAME}.elf
    src/main.c
    src/app.c
    src/ui/home.c
    src/ui/lua_ui.c
    src/catalog/catalog.c
    src/catalog/favorites.c
    src/catalog/local_library.c
    src/providers/provider_registry.c
    src/providers/streamingcommunity_adapter.c
    src/providers/extractor_adapters.c
    src/providers/iptv_presets.c
    src/providers/iptv_adapter.c
    src/providers/iptv_parser.c
    src/providers/xmltv.c
    src/providers/iptv.c
    src/providers/extractor_registry.c
        src/providers/direct_hls.c
    src/providers/dailymotion_parser.c
    src/providers/dailymotion.c
    src/providers/tmdb_parser.c
    src/providers/streamingcommunity_parser.c
    src/providers/streamingcommunity_inertia.c
    src/providers/tmdb.c
    src/providers/streamingcommunity.c
    src/net/http.c
    src/net/http_stream.c
    src/net/url_policy.c
    src/playback/yuv.c
    src/i18n.c
    src/i18n_vita.c
    src/playback/vita_player.c
    src/playback/player_resume.c
    src/playback/player_subtitles.c
    src/pad.c
)

option(SF_ENABLE_FFMPEG_HLS "Build the optional FFmpeg HLS/network I/O backend" OFF)
set(SF_FFMPEG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/build/ffmpeg-vita" CACHE PATH
    "Prefix produced by tools/build-ffmpeg-vita.sh")

if(SF_ENABLE_FFMPEG_HLS)
    foreach(lib avformat avcodec avutil swresample swscale)
        if(NOT EXISTS "${SF_FFMPEG_ROOT}/lib/lib${lib}.a")
            message(FATAL_ERROR "Missing FFmpeg-vita static library: ${SF_FFMPEG_ROOT}/lib/lib${lib}.a")
        endif()
        add_library(sf_ffmpeg_${lib} STATIC IMPORTED GLOBAL)
        set_target_properties(sf_ffmpeg_${lib} PROPERTIES
            IMPORTED_LOCATION "${SF_FFMPEG_ROOT}/lib/lib${lib}.a")
    endforeach()
    if(NOT EXISTS "${SF_FFMPEG_ROOT}/include/libavformat/avformat.h")
        message(FATAL_ERROR "Missing FFmpeg-vita headers in ${SF_FFMPEG_ROOT}/include")
    endif()
    target_sources(${PROJECT_NAME}.elf PRIVATE
        src/net/ffmpeg_http.c
        src/playback/ffmpeg_probe.c
        src/playback/ffmpeg_player.c
    )
    target_include_directories(${PROJECT_NAME}.elf PRIVATE "${SF_FFMPEG_ROOT}/include")
    target_compile_definitions(${PROJECT_NAME}.elf PRIVATE SF_ENABLE_FFMPEG_HLS=1)
    target_link_libraries(${PROJECT_NAME}.elf PRIVATE
        sf_ffmpeg_avformat
        sf_ffmpeg_avcodec
        sf_ffmpeg_swresample
        sf_ffmpeg_swscale
        sf_ffmpeg_avutil
        SceVideodec_stub
        SceAudiodec_stub
        SceCodecEngine_stub
    )
endif()

target_include_directories(${PROJECT_NAME}.elf PRIVATE include)
target_link_libraries(${PROJECT_NAME}.elf PRIVATE streamflix_lua)

target_compile_options(${PROJECT_NAME}.elf PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_link_libraries(${PROJECT_NAME}.elf PRIVATE
    vita2d
    freetype
    bz2
    png
    jpeg
    z
    streamflix_jansson
    m
    SceCtrl_stub
    SceIofilemgr_stub
    SceNet_stub
    SceNetCtl_stub
    SceHttp_stub
    SceSsl_stub
    SceAppMgr_stub
    SceCommonDialog_stub
    SceDisplay_stub
    SceGxm_stub
    ScePgf_stub
    SceSysmodule_stub
    SceAvPlayer_stub
    SceAudio_stub
    SceLibKernel_stub
)

vita_create_self(eboot.bin ${PROJECT_NAME}.elf)

# Bundle Outfit locally so the interface never depends on a system font or network.
vita_create_vpk(
    ${PROJECT_NAME}.vpk
    ${VITA_TITLEID}
    eboot.bin
    VERSION ${VITA_VERSION}
    NAME "${VITA_APP_NAME}"
    FILE ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/Outfit-Variable.ttf assets/fonts/Outfit-Variable.ttf
    FILE ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/OFL-Outfit.txt assets/fonts/OFL-Outfit.txt
    FILE ${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/streamflix-nu-vita_nulogo.png assets/fonts/streamflix-nu-vita_nulogo.png
    FILE ${CMAKE_CURRENT_SOURCE_DIR}/ui/main.lua ui/main.lua
)
