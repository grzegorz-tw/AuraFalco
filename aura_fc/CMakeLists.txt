cmake_minimum_required(VERSION 3.20)

project(Aura_FC
	VERSION 0.0.1
	DESCRIPTION "Aura Flight Controller"
	LANGUAGES C ASM
)

add_executable(aura_fc
	src/main.c
	
	#STM32 startup
	stm32/startup/startup_stm32f429xx.s
	stm32/platform/system_stm32f4xx.c
	
	#HAL core
	stm32/platform/stm32f4xx_hal.c
	stm32/platform/stm32f4xx_hal_cortex.c
	
	#HAL clock, power and flash
	stm32/platform/stm32f4xx_hal_rcc.c
	stm32/platform/stm32f4xx_hal_rcc_ex.c
	stm32/platform/stm32f4xx_hal_flash.c
	stm32/platform/stm32f4xx_hal_flash_ex.c
	stm32/platform/stm32f4xx_hal_pwr.c
	stm32/platform/stm32f4xx_hal_pwr_ex.c
	
	#GPIO, I2C and PWM (TIM)
	stm32/platform/stm32f4xx_hal_gpio.c
	stm32/platform/stm32f4xx_hal_i2c.c
	stm32/platform/stm32f4xx_hal_i2c_ex.c
	stm32/platform/stm32f4xx_hal_tim.c
	stm32/platform/stm32f4xx_hal_tim_ex.c
	
)

set(LINKER_SCRIPT
    ${CMAKE_CURRENT_SOURCE_DIR}/stm32/linker/stm32f429zi.ld
)

if(NOT EXISTS ${LINKER_SCRIPT})
    message(FATAL_ERROR "Linker script not found: ${LINKER_SCRIPT}")
endif()

target_compile_definitions(aura_fc PRIVATE
    STM32F429xx
    USE_HAL_DRIVER
)
target_compile_options(aura_fc PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -ffunction-sections
    -fdata-sections
)

target_link_options(aura_fc PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -T${LINKER_SCRIPT}
    -Wl,--gc-sections
    -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/aura_fc.map
)

add_subdirectory(../common)

target_include_directories(aura_fc PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/inc
	
	#STM32 headers
	${CMAKE_CURRENT_SOURCE_DIR}/stm32/include
	${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Include
	${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx/Include
	${CMAKE_CURRENT_SOURCE_DIR}/Drivers/STM32F4xx_HAL_Driver/Inc
	
)
