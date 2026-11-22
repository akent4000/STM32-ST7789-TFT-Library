cmake_minimum_required(VERSION 3.20)

option(TFT_HOST_TESTS "Build native display and graphics tests" OFF)
if(TFT_HOST_TESTS)
    project(ST7789-Host-Tests LANGUAGES C)
    enable_testing()
    add_subdirectory(tests)
    return()
endif()

include(cmake/target.cmake)
include(cmake/gcc-arm-none-eabi.cmake)
project(STM32-ST7789-TFT-Library LANGUAGES C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(firmware ${PROJECT_NAME})
set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/stm32f103x8_flash.ld")

set(TFT_APP "bringup" CACHE STRING "Firmware mode")
set_property(CACHE TFT_APP PROPERTY STRINGS bringup demo benchmark monitor)
set(TFT_SPI_DIVISOR "8" CACHE STRING "SPI1 clock divisor (2 through 256, power of two)")
set_property(CACHE TFT_SPI_DIVISOR PROPERTY STRINGS 2 4 8 16 32 64 128 256)
option(TFT_CLOCK_60MHZ "Use the 8 MHz HSE crystal and PLL for a 60 MHz system clock" OFF)
option(TFT_SPI_DMA "Use SPI1 TX DMA for bulk pixel transfers" OFF)
option(TFT_INVERT_COLORS "Enable ST7789 display inversion" ON)
option(TFT_COLOR_ORDER_BGR "Select BGR panel order in MADCTL" OFF)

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
elseif(TFT_APP STREQUAL "benchmark")
    target_sources(${firmware} PRIVATE Src/benchmark.c)
    target_compile_definitions(${firmware} PRIVATE TFT_BENCHMARK)
elseif(TFT_APP STREQUAL "monitor")
    target_sources(${firmware} PRIVATE Src/pc_monitor.c Src/pc_monitor_protocol.c Src/pc_monitor_rtt.c Src/usart1.c)
    target_compile_definitions(${firmware} PRIVATE TFT_MONITOR)
elseif(NOT TFT_APP STREQUAL "bringup")
    message(FATAL_ERROR "Unknown TFT_APP: ${TFT_APP}")
endif()
if(NOT TFT_SPI_DIVISOR MATCHES "^(2|4|8|16|32|64|128|256)$")
    message(FATAL_ERROR "Invalid SPI1 clock divisor: ${TFT_SPI_DIVISOR}")
endif()
if(TFT_CLOCK_60MHZ AND TFT_SPI_DIVISOR STREQUAL "2")
    message(FATAL_ERROR "SPI1 at 30 MHz exceeds the STM32F103 rating")
endif()
target_compile_definitions(${firmware} PRIVATE
    BOARD_SPI_DIVISOR=${TFT_SPI_DIVISOR}
    BOARD_CLOCK_60MHZ=$<BOOL:${TFT_CLOCK_60MHZ}>
    BOARD_SPI_DMA=$<BOOL:${TFT_SPI_DMA}>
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
