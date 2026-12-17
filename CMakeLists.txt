cmake_minimum_required(VERSION 3.20)

include(cmake/target.cmake)
include(cmake/gcc-arm-none-eabi.cmake)
project(STM32-ST7789-TFT-Library LANGUAGES C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(firmware ${PROJECT_NAME})
set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/stm32f103x8_flash.ld")

set(TFT_APP "demo" CACHE STRING "Firmware mode")
set_property(CACHE TFT_APP PROPERTY STRINGS demo pc_monitor)
option(TFT_INVERT_COLORS "Enable ST7789 display inversion" ON)
option(TFT_COLOR_ORDER_BGR "Select BGR panel order in MADCTL" OFF)
option(TFT_SPI_DMA "Use DMA1 for SPI pixel transfers" ON)

add_executable(${firmware}
    Src/startup_stm32f103xx.S
    Src/main.c
    Src/clock.c
    Src/gpio.c
    Src/board.c
    Src/timebase.c
    Src/spi1.c
    Src/panel_bus.c
    Src/st7789.c
    Src/tft_graphics.c
    Src/tft_fonts.c
    Src/tft_text.c
)
if(TFT_APP STREQUAL "demo")
    target_sources(${firmware} PRIVATE Src/demo.c)
    target_compile_definitions(${firmware} PRIVATE TFT_DEMO)
elseif(TFT_APP STREQUAL "pc_monitor")
    target_sources(${firmware} PRIVATE Src/pc_monitor.c Src/monitor_view.c Src/pc_monitor_protocol.c Src/pc_monitor_rtt.c)
    target_compile_definitions(${firmware} PRIVATE TFT_MONITOR)
else()
    message(FATAL_ERROR "Expected demo or pc_monitor, got: ${TFT_APP}")
endif()
target_compile_definitions(${firmware} PRIVATE
    TFT_SPI_DMA=$<BOOL:${TFT_SPI_DMA}>
    ST7789_INVERT_COLORS=$<BOOL:${TFT_INVERT_COLORS}>
    ST7789_COLOR_ORDER_BGR=$<BOOL:${TFT_COLOR_ORDER_BGR}>
)
set_target_properties(${firmware} PROPERTIES
    SUFFIX ".elf"
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
    LINK_DEPENDS "${linker_script}"
)
target_include_directories(${firmware} PRIVATE Inc)
target_compile_options(${firmware} PRIVATE
    ${CPU_FLAGS}
    "$<$<COMPILE_LANGUAGE:C>:-ffreestanding;-Wall;-Wextra;-Wpedantic;-fstack-usage>"
    $<$<CONFIG:Debug>:-Og;-g3>
    $<$<CONFIG:Release>:-Os>
)
target_link_options(${firmware} PRIVATE
    ${CPU_FLAGS}
    -nostdlib
    "-T${linker_script}"
    "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/${firmware}.map"
    -Wl,--gc-sections,--print-memory-usage
)
target_link_libraries(${firmware} PRIVATE gcc)

add_custom_command(TARGET ${firmware} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary "$<TARGET_FILE:${firmware}>" "$<TARGET_FILE_DIR:${firmware}>/${firmware}.bin"
    COMMAND ${CMAKE_SIZE} "$<TARGET_FILE:${firmware}>"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/${firmware}.bin"
    VERBATIM
)

if(CMAKE_HOST_WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/flash/CMakeLists.txt")
    add_subdirectory(tools/flash)
endif()
