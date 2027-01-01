cmake_minimum_required(VERSION 3.21)
project(besc_foc C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Logika kendali, tanpa hardware. Dipakai bersama oleh firmware dan uji di PC.
add_library(core STATIC
  core/foc_math.c core/svpwm.c core/current_sense.c core/current_ctrl.c
  core/field_weakening.c core/hall.c core/protection.c core/drive.c)
target_include_directories(core PUBLIC core config)
target_compile_options(core PUBLIC -Wall -Wextra -Werror -Wshadow)
target_compile_options(core PRIVATE -O2 -fno-math-errno -Wdouble-promotion)

if(CMAKE_CROSSCOMPILING)
  set(DEV third_party/cmsis_device_f4)
  add_executable(besc_foc.elf
    app/main.c app/cli.c app/temperature.c
    drivers/board.c drivers/pwm_tim1.c drivers/adc.c drivers/hall_tim3.c drivers/uart3.c
    ${DEV}/system_stm32f4xx.c ${DEV}/startup_stm32f405xx.s)
  target_include_directories(besc_foc.elf PRIVATE app drivers)
  target_include_directories(besc_foc.elf SYSTEM PRIVATE ${DEV} third_party/cmsis_core)
  target_compile_definitions(besc_foc.elf PRIVATE STM32F405xx HSE_VALUE=8000000u)
  target_compile_options(besc_foc.elf PRIVATE $<$<COMPILE_LANGUAGE:C>:-O2 -fno-math-errno -Wdouble-promotion>)
  target_link_options(besc_foc.elf PRIVATE
    -T${CMAKE_SOURCE_DIR}/cmake/stm32f405rg.ld -Wl,-Map=besc_foc.map,--gc-sections
    -Wl,--fatal-warnings,--no-warn-rwx-segments -nostartfiles --specs=nano.specs)
  target_link_libraries(besc_foc.elf PRIVATE core m)
  set_target_properties(besc_foc.elf PROPERTIES LINK_DEPENDS ${CMAKE_SOURCE_DIR}/cmake/stm32f405rg.ld)
  add_custom_command(TARGET besc_foc.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary besc_foc.elf besc_foc.bin
    COMMAND ${CMAKE_SIZE} besc_foc.elf)
else()
  enable_testing()
  add_executable(test_core tests/test_drive.c tests/test_units.c tests/plant.c)
  target_compile_options(test_core PRIVATE -O2)
  target_link_libraries(test_core PRIVATE core m)
  add_test(NAME core COMMAND test_core)
endif()
