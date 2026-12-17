# CMake Tools' Run button lists only EXECUTABLE targets. Keep the Windows
# launcher rule in this directory so the firmware still uses the ARM linker.
file(GLOB bundles "$ENV{LOCALAPPDATA}/stm32cube/bundles/programmer/*")
list(SORT bundles COMPARE NATURAL ORDER DESCENDING)
find_program(STM32_PROGRAMMER NAMES STM32_Programmer_CLI.exe
    HINTS ${bundles} PATH_SUFFIXES bin)
if(NOT STM32_PROGRAMMER)
    message(STATUS "Flash unavailable: set STM32_PROGRAMMER to STM32_Programmer_CLI.exe")
    return()
endif()

file(TO_NATIVE_PATH "${STM32_PROGRAMMER}" programmer)
configure_file(flash.cmd.in launcher.cmd @ONLY NEWLINE_STYLE CRLF)
set(CMAKE_ASM_LINK_EXECUTABLE
    "\"<CMAKE_COMMAND>\" -E copy <OBJECTS> <TARGET>")
set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/launcher.cmd"
    PROPERTIES EXTERNAL_OBJECT TRUE)
add_executable(Flash "${CMAKE_CURRENT_BINARY_DIR}/launcher.cmd")
set_target_properties(Flash PROPERTIES LINKER_LANGUAGE ASM SUFFIX ".cmd"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_dependencies(Flash ${firmware})
