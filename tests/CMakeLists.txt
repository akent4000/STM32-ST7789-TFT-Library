add_executable(tft_tests
    test_display.c
    ../Src/st7789.c
    ../Src/tft_graphics.c
    ../Src/tft_fonts.c
    ../Src/tft_text.c
)
add_executable(monitor_protocol_tests test_monitor_protocol.c ../Src/pc_monitor_protocol.c)
foreach(test_target IN ITEMS tft_tests monitor_protocol_tests)
    target_include_directories(${test_target} PRIVATE ../Inc)
    set_target_properties(${test_target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(${test_target} PRIVATE /W4)
    else()
        target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
add_test(NAME tft_display COMMAND tft_tests)
add_test(NAME monitor_protocol COMMAND monitor_protocol_tests)
