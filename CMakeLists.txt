cmake_minimum_required(VERSION 3.20)
project(moonacid C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(MNA_BUILD_HOST "Build host simulator" ON)
option(MNA_BUILD_TESTS "Build unit tests" ON)
option(MNA_BUILD_TOOLS "Build offline tools" ON)
option(MNA_BUILD_WEB "Build Emscripten WebAssembly target" OFF)

# Strict C11 warnings
if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
endif()

# Portable core library (zero platform headers allowed inside core/)
file(GLOB_RECURSE MNA_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.c"
)

add_library(mna_core STATIC ${MNA_CORE_SOURCES})
target_include_directories(mna_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/dsp"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/ui"
)
if (UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(mna_core PUBLIC m)
endif()

# Headless test HAL + unit tests
if (MNA_BUILD_TESTS AND NOT MNA_BUILD_WEB)
    enable_testing()
    add_library(mna_hal_test STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/test/mna_hal_test.c"
    )
    target_include_directories(mna_hal_test PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
    )

    function(mna_add_unit_test name src)
        add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/mna_test"
            "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        )
        target_link_libraries(${name} PRIVATE mna_core mna_hal_test)
        if (UNIX AND NOT APPLE)
            target_link_libraries(${name} PRIVATE m)
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    mna_add_unit_test(test_spsc    tests/unit/test_spsc.c)
    mna_add_unit_test(test_dsp     tests/unit/test_dsp.c)
    mna_add_unit_test(test_acid    tests/unit/test_acid.c)
    mna_add_unit_test(test_drums   tests/unit/test_drums.c)
    mna_add_unit_test(test_mixer   tests/unit/test_mixer.c)
    mna_add_unit_test(test_seq     tests/unit/test_seq.c)
    mna_add_unit_test(test_ui      tests/unit/test_ui.c)
    mna_add_unit_test(test_storage tests/unit/test_storage.c)
    mna_add_unit_test(test_engineering_suite tests/unit/test_engineering_suite.c)
endif()

# Offline tools
if (MNA_BUILD_TOOLS AND NOT MNA_BUILD_WEB)
    add_executable(render_wav
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/render_wav/render_wav.c"
    )
    target_link_libraries(render_wav PRIVATE mna_core)
    set_target_properties(render_wav PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools"
    )

    add_executable(bench
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/bench/bench_main.c"
    )
    target_link_libraries(bench PRIVATE mna_core)
    set_target_properties(bench PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools"
    )

    add_executable(sysex_tool
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/sysex/sysex_tool.c"
    )
    target_link_libraries(sysex_tool PRIVATE mna_core)
    set_target_properties(sysex_tool PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools"
    )

    add_executable(mna_verify
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_suite/mna_verify.c"
    )
    target_link_libraries(mna_verify PRIVATE mna_core)
    set_target_properties(mna_verify PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools"
    )
endif()

# Host simulator (SDL2 if available, otherwise Win32 native on Windows)
if (MNA_BUILD_HOST AND NOT MNA_BUILD_WEB)
    add_executable(moonacid_host
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/host-sdl/main_host.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/host-sdl/mna_hal_host.c"
    )
    target_include_directories(moonacid_host PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
    )
    target_link_libraries(moonacid_host PRIVATE mna_core)

    find_package(SDL2 QUIET)
    if (SDL2_FOUND)
        target_compile_definitions(moonacid_host PRIVATE MNA_USE_SDL2=1)
        if (TARGET SDL2::SDL2)
            target_link_libraries(moonacid_host PRIVATE SDL2::SDL2)
        else()
            target_include_directories(moonacid_host PRIVATE ${SDL2_INCLUDE_DIRS})
            target_link_libraries(moonacid_host PRIVATE ${SDL2_LIBRARIES})
        endif()
    elseif (WIN32)
        target_link_libraries(moonacid_host PRIVATE winmm gdi32 user32)
    endif()
endif()

# WebAssembly (Emscripten) target
if (MNA_BUILD_WEB OR EMSCRIPTEN)
    add_executable(moonacid_web
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/main_web.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/mna_hal_web.c"
    )
    target_include_directories(moonacid_web PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
    )
    target_link_libraries(moonacid_web PRIVATE mna_core)
    target_compile_options(moonacid_web PRIVATE "-sUSE_SDL=2")
    target_link_options(moonacid_web PRIVATE
        "-sUSE_SDL=2"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_main','_malloc','_free','_mna_web_wake','_mna_web_set_page','_mna_web_set_master','_mna_web_btn','_mna_web_btn_down','_mna_web_btn_up','_mna_web_key','_mna_web_key_up','_mna_web_enc','_mna_web_set_acidgen','_mna_web_set_randmix','_mna_web_get_state','_mna_web_get_sysex_max','_mna_web_export_sysex','_mna_web_import_sysex']"
        "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','HEAPU8','HEAP32']"
    )
    set_target_properties(moonacid_web PROPERTIES
        OUTPUT_NAME "moonacid"
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/web/wasm"
    )
endif()
