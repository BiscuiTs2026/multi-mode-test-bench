cmake_minimum_required(VERSION 3.20)
project(pm_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Static CRT so the test binary runs without a Visual Studio environment.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_executable(pm_host_tests
    test_main.c
    test_oled.c
    pm_osal_host.c
    pm_port_mock.c
    ../../src/core/pm_err.c
    ../../src/core/pm_event.c
    ../../src/core/pm_ringbuf.c
    ../../src/core/pm_gpio.c
    ../../src/core/pm_uart.c
    ../../src/core/pm_cmd.c
    ../../src/core/pm_cmd_table.c
    ../../src/common/pm_linebuf.c
    ../../src/common/pm_env_alarm.c
    ../../src/common/pm_m2_math.c
    ../../src/common/pm_time.c
    ../../src/core/pm_rtc.c
    ../../src/core/pm_bkp.c
    ../../src/components/pm_cmd/pm_cmd_out.c
    ../../src/components/oled_ch1116/oled_ch1116.c
    ../../src/components/oled_ui/oled_ui_page.c
)

target_include_directories(pm_host_tests PRIVATE
    ../../include/pm
    ../../include
    ../../src/port/stm32f1
    ../../src/components/oled_ch1116
    ../../src/components/oled_ui
    ../../src/components/aht20_dev
    ../../src/components/adc_dev
    ../../src/components/encoder_dev
    ../../src/components/env_mon_dev
    ../../src/components/m2_dev
    ../../src/components/m3_dev
    ../../src/components/m4_dev
    ../../src/components/mode_dev
    ../../src/components/track_dev
)

if(MSVC)
    target_compile_options(pm_host_tests PRIVATE /W4)
else()
    target_compile_options(pm_host_tests PRIVATE -Wall -Wextra -Wshadow -Werror)
endif()

add_executable(pm_rtos_host_tests
    test_rtos.c
    ../../src/core/pm_cmd.c
    ../../src/components/mode_dev/mode_dev.c
    ../../src/components/keypad_dev/keypad_dev.c
)
target_include_directories(pm_rtos_host_tests PRIVATE
    ../../include/pm
    ../../include
    ../../src/components/mode_dev
    ../../src/components/keypad_dev
    ../../src/components/env_mon_dev
    ../../src/components/m2_dev
    ../../src/components/m3_dev
    ../../src/components/m4_dev
    ../../src/components/aht20_dev
    ../../src/components/adc_dev
    ../../src/components/encoder_dev
    ../../src/components/track_dev
    ../../src/components/rgb_dev
)
if(MSVC)
    target_compile_options(pm_rtos_host_tests PRIVATE /W4)
else()
    target_compile_options(pm_rtos_host_tests PRIVATE -Wall -Wextra -Wshadow -Werror)
endif()
