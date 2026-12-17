set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if(NOT CPU STREQUAL "Cortex-M3" OR NOT BYTE_ORDER STREQUAL "Little-endian")
    message(FATAL_ERROR "This project targets the STM32F103 (little-endian Cortex-M3)")
endif()
set(CPU_FLAGS -mcpu=cortex-m3 -mlittle-endian -mthumb)

set(TOOLCHAIN_PREFIX arm-none-eabi-)
set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}gcc)
set(CMAKE_ASM_COMPILER ${CMAKE_C_COMPILER})
set(CMAKE_OBJCOPY ${TOOLCHAIN_PREFIX}objcopy)
set(CMAKE_SIZE ${TOOLCHAIN_PREFIX}size)
set(CMAKE_C_FLAGS "-fdata-sections -ffunction-sections -Wno-comment")

# The firmware target selects its own optimization and debug flags.
foreach(config DEBUG RELEASE)
    set(CMAKE_C_FLAGS_${config} "")
    set(CMAKE_ASM_FLAGS_${config} "")
    set(CMAKE_EXE_LINKER_FLAGS_${config} "")
endforeach()
