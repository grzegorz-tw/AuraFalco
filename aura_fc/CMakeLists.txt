cmake_minimum_required(VERSION 3.20)

project(Aura_FC
	VERSION 0.0.1
	DESCRIPTION "Aura Flight Controller"
	LANGUAGES C
)

add_executable(aura_fc
	src/main.c
	stm32/startup/startup_stm32f4xx.s
	stm32/platform/system_stm32f4xx.c
)

set(LINKER_SCRIPT
    ${CMAKE_CURRENT_SOURCE_DIR}/stm32/linker/stm32f429zi.ld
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
)
