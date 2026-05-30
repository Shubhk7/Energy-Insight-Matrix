cmake_minimum_required(VERSION 3.16)

project(EnergyInsightMatrix VERSION 8.0.0 LANGUAGES CXX)

# ─── C++ standard ────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── MSVC: UTF-8 source files + disable legacy warnings ──────────────────────
# Must come BEFORE find_package so the flags apply to every translation unit,
# including the MOC-generated ones.
if(MSVC)
    add_compile_options(
        /utf-8          # treat all .cpp/.h as UTF-8 (fixes C4828 on emoji/box chars)
        /W3             # warning level 3
        /wd4828         # suppress C4828 residuals just in case
        /MP             # multi-processor compilation
        /Zc:__cplusplus # report correct __cplusplus value (required by Qt 6)
        /permissive-    # strict conformance
    )
    # Tell the linker we want a Windows subsystem (no console)
    add_link_options(/SUBSYSTEM:WINDOWS)
endif()

# ─── Qt auto-tools ───────────────────────────────────────────────────────────
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ─── Qt installation path ────────────────────────────────────────────────────
# CHANGE THIS if your Qt is installed elsewhere.
set(CMAKE_PREFIX_PATH "C:/Qt/6.11.0/msvc2022_64")

# ─── Find Qt modules ─────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Network
    Charts
)

# ─── Collect sources ─────────────────────────────────────────────────────────
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/*.h")

# ─── Executable ──────────────────────────────────────────────────────────────
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
)

# ─── Include paths ───────────────────────────────────────────────────────────
target_include_directories(${PROJECT_NAME} PRIVATE include)

# ─── Link Qt ─────────────────────────────────────────────────────────────────
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Charts
)

# ─── Windows subsystem (no console popup) ────────────────────────────────────
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/config"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config"
    COMMENT "Copying config files to output directory..."
)
