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

add_subdirectory(../common)

target_include_directories(aura_fc PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/inc
}
