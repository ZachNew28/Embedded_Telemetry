cmake_minimum_required(VERSION 3.22)

project(
    embedded_telemetry_firmware
    LANGUAGES C CXX ASM
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(TARGET_NAME embedded-telemetry-firmware)

# Dependency directories
set(HAL_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F4xx_HAL_Driver
)

set(CMSIS_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS
)

set(BSP_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/BSP/STM32F4xx-Nucleo
)

set(FREERTOS_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/Middlewares/Third_Party/FreeRTOS/Source
)

# Application firmware
set(APP_SOURCES
    Core/Src/main.c
    Core/Src/freertos.c
    Core/Src/stm32f4xx_it.c
    Core/Src/stm32f4xx_hal_msp.c
    Core/Src/stm32f4xx_hal_timebase_tim.c
    Core/Src/system_stm32f4xx.c
    Core/Src/syscalls.c
    Core/Src/sysmem.c

    Core/Src/mpu6050_cpp.cpp
    Core/Src/bme280_cpp.cpp
    Core/Src/v2_cpp_bridge.cpp
    Core/Src/telemetry_protocol.cpp

    Core/Startup/startup_stm32f446retx.s
)

# STM32 HAL drivers
set(HAL_SOURCES
    ${HAL_DIR}/Src/stm32f4xx_hal.c
    ${HAL_DIR}/Src/stm32f4xx_hal_cortex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_rcc.c
    ${HAL_DIR}/Src/stm32f4xx_hal_rcc_ex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_flash.c
    ${HAL_DIR}/Src/stm32f4xx_hal_flash_ex.c
    ${HAL_DIR}/Src/stm32f4xx_hal_flash_ramfunc.c

    ${HAL_DIR}/Src/stm32f4xx_hal_gpio.c
    ${HAL_DIR}/Src/stm32f4xx_hal_exti.c

    ${HAL_DIR}/Src/stm32f4xx_hal_dma.c
    ${HAL_DIR}/Src/stm32f4xx_hal_dma_ex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_pwr.c
    ${HAL_DIR}/Src/stm32f4xx_hal_pwr_ex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_tim.c
    ${HAL_DIR}/Src/stm32f4xx_hal_tim_ex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_i2c.c
    ${HAL_DIR}/Src/stm32f4xx_hal_i2c_ex.c

    ${HAL_DIR}/Src/stm32f4xx_hal_spi.c

    ${HAL_DIR}/Src/stm32f4xx_hal_uart.c
)

# FreeRTOS kernel and CMSIS-RTOS v2
set(FREERTOS_SOURCES
    ${FREERTOS_DIR}/croutine.c
    ${FREERTOS_DIR}/event_groups.c
    ${FREERTOS_DIR}/list.c
    ${FREERTOS_DIR}/queue.c
    ${FREERTOS_DIR}/stream_buffer.c
    ${FREERTOS_DIR}/tasks.c
    ${FREERTOS_DIR}/timers.c

    ${FREERTOS_DIR}/CMSIS_RTOS_V2/cmsis_os2.c

    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F/port.c

    ${FREERTOS_DIR}/portable/MemMang/heap_4.c
)

add_executable(${TARGET_NAME}
    ${APP_SOURCES}
    ${HAL_SOURCES}
    ${FREERTOS_SOURCES}

    ${BSP_DIR}/stm32f4xx_nucleo.c
)

set_target_properties(${TARGET_NAME} 
    PROPERTIES SUFFIX ".elf"
)

target_include_directories(${TARGET_NAME} PRIVATE 
    Core/Inc

    ${HAL_DIR}/Inc
    ${HAL_DIR}/Inc/Legacy

    ${CMSIS_DIR}/Include
    ${CMSIS_DIR}/Device/ST/STM32F4xx/Include

    ${BSP_DIR}

    ${FREERTOS_DIR}/include
    ${FREERTOS_DIR}/CMSIS_RTOS_V2
    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F
)

target_compile_definitions(${TARGET_NAME} PRIVATE
    USE_HAL_DRIVER
    USE_NUCLEO_64
    STM32F446xx

    $<$<CONFIG:Debug>:DEBUG>
)

target_compile_options(${TARGET_NAME} PRIVATE
    -Wall
    -ffunction-sections
    -fdata-sections
    -fstack-usage

    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:Debug>:-g3>
)

set(LINKER_SCRIPT 
    ${CMAKE_CURRENT_SOURCE_DIR}/STM32F446RETX_FLASH.ld
)

target_link_options(${TARGET_NAME} PRIVATE
    "-T${LINKER_SCRIPT}"

    --specs=nano.specs
    --specs=nosys.specs 

    -Wl,--gc-sections
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.map"

    -u _printf_float
)

target_link_libraries(${TARGET_NAME} PRIVATE m)

set_property(TARGET ${TARGET_NAME} 
    APPEND PROPERTY LINK_DEPENDS "${LINKER_SCRIPT}"
)

# Generate additional firmware artifacts
add_custom_command(
    TARGET ${TARGET_NAME}
    POST_BUILD

    COMMAND ${CMAKE_OBJCOPY}
        -O ihex
        $<TARGET_FILE:${TARGET_NAME}>
        ${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.hex
    
    COMMAND ${CMAKE_OBJCOPY}
        -O binary
        $<TARGET_FILE:${TARGET_NAME}>
        ${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.bin
    
    COMMAND ${CMAKE_SIZE}
        $<TARGET_FILE:${TARGET_NAME}>
    
    COMMENT "Generating firmware artifacts and memory report"
    VERBATIM
)