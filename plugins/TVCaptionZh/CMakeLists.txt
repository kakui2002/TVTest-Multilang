cmake_minimum_required(VERSION 3.28)
project(TVCaptionZh LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ARIBCC_NO_RENDERER ON CACHE BOOL "Decoder only" FORCE)
set(ARIBCC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ARIBCC_SHARED_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/libaribcaption EXCLUDE_FROM_ALL)

set(CORE_SOURCES
    src/json_util.cpp
    src/caption_cleanup.cpp
    src/translate_api.cpp
    src/translate_cache.cpp
    src/caption_gate.cpp
    src/ts_demux.cpp
    src/plugin_config.cpp
)

if(WIN32)
    enable_language(RC)
    if(MINGW)
        set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} --codepage=65001")
    endif()
    add_library(TVCaptionZh SHARED
        ${CORE_SOURCES}
        src/http_client_win.cpp
        src/translator.cpp
        src/caption_extract.cpp
        src/overlay.cpp
        src/osd_client.cpp
        src/debug_log.cpp
        src/settings_dialog.cpp
        src/plugin.cpp
        src/plugin.def
        src/TVCaptionZh.rc
    )
    set_property(SOURCE src/TVCaptionZh.rc APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_include_directories(TVCaptionZh PRIVATE src third_party third_party/libaribcaption/include)
    target_compile_definitions(TVCaptionZh PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
    target_link_libraries(TVCaptionZh PRIVATE aribcaption winhttp winhttp gdi32 user32 shell32 comctl32 comdlg32)
    if(MINGW)
        target_compile_options(TVCaptionZh PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
    endif()
    set_target_properties(TVCaptionZh PROPERTIES
        PREFIX ""
        OUTPUT_NAME "TVCaptionZh"
        SUFFIX ".tvtp"
    )
    if(MINGW)
        target_link_options(TVCaptionZh PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
else()
    add_executable(tvcaptionzh_tests
        ${CORE_SOURCES}
        src/http_client_stub.cpp
        src/translator.cpp
        tests/test_main.cpp
    )
    target_include_directories(tvcaptionzh_tests PRIVATE src)
    target_compile_features(tvcaptionzh_tests PRIVATE cxx_std_17)
    enable_testing()
    add_test(NAME tvcaptionzh_tests COMMAND tvcaptionzh_tests)
endif()
