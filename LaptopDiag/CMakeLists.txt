cmake_minimum_required(VERSION 3.25)
project(LaptopDiag VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WINPE_BUILD "Build for Windows PE environment" OFF)

if(WINPE_BUILD)
    add_compile_definitions(WINPE_BUILD)
endif()

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/W4 /permissive- /utf-8)
    add_link_options(/MANIFEST:EMBED /MANIFESTINPUT:${CMAKE_SOURCE_DIR}/app.manifest)
endif()

set(VCPKG_MANIFEST_MODE ON)

find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        docking
)
FetchContent_Declare(
    implot
    GIT_REPOSITORY https://github.com/epezent/implot.git
    GIT_TAG        v0.16
)
FetchContent_MakeAvailable(imgui implot)

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)

set(IMPLOT_SOURCES
    ${implot_SOURCE_DIR}/implot.cpp
    ${implot_SOURCE_DIR}/implot_items.cpp
)

set(SOURCES
    src/main.cpp
    src/app/application.cpp
    src/app/config.cpp
    src/core/environment.cpp
    src/core/logger.cpp
    src/hardware/hw_common.cpp
    src/hardware/cpu.cpp
    src/hardware/memory.cpp
    src/hardware/storage.cpp
    src/hardware/display.cpp
    src/hardware/gpu.cpp
    src/hardware/battery.cpp
    src/hardware/network.cpp
    src/hardware/ports.cpp
    src/hardware/audio.cpp
    src/hardware/input.cpp
    src/hardware/webcam.cpp
    src/hardware/thermal.cpp
    src/testing/test_engine.cpp
    src/testing/stress_cpu.cpp
    src/testing/stress_memory.cpp
    src/testing/stress_storage.cpp
    src/testing/grading.cpp
    src/cloud/api_client.cpp
    src/cloud/auth_manager.cpp
    src/cloud/subscription.cpp
    src/cloud/sync_engine.cpp
    src/database/local_db.cpp
    src/reports/report_generator.cpp
    src/reports/qr_generator.cpp
    src/ui/theme.cpp
    src/ui/screens/login_screen.cpp
    src/ui/screens/dashboard_screen.cpp
    src/ui/screens/testing_screen.cpp
    src/ui/screens/results_screen.cpp
    src/ui/screens/history_screen.cpp
    src/ui/screens/subscription_screen.cpp
    src/ui/screens/settings_screen.cpp
    src/ui/widgets/grade_badge.cpp
    src/ui/widgets/progress_ring.cpp
    src/ui/widgets/hardware_card.cpp
    src/ui/widgets/notification.cpp
    src/utils/string_utils.cpp
    src/utils/wmi_helper.cpp
    src/utils/win32_utils.cpp
    third_party/qrcodegen/qrcodegen.c
    third_party/miniz/miniz.c
    ${IMGUI_SOURCES}
    ${IMPLOT_SOURCES}
)

add_executable(LaptopDiag WIN32 ${SOURCES})

target_include_directories(LaptopDiag PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${implot_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/third_party/qrcodegen
    ${CMAKE_SOURCE_DIR}/third_party/miniz
)

target_compile_definitions(LaptopDiag PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    UNICODE
    _UNICODE
    IMGUI_DEFINE_MATH_OPERATORS
)

target_link_libraries(LaptopDiag PRIVATE
    cpr::cpr
    nlohmann_json::nlohmann_json
    unofficial::sqlite3::sqlite3
    d3d11
    dxgi
    d3dcompiler
    dwmapi
    wbemuuid
    setupapi
    wlanapi
    bthprops
    iphlpapi
    winmm
    crypt32
    ole32
    oleaut32
    uuid
    shlwapi
    gdi32
    user32
    shell32
    advapi32
)

set_target_properties(LaptopDiag PROPERTIES
    OUTPUT_NAME "LaptopDiag"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

add_custom_command(TARGET LaptopDiag POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:LaptopDiag>/assets
    COMMENT "Copying assets to output directory"
)
