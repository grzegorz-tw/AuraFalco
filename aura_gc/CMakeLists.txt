cmake_minimum_required(VERSION 3.20)

project(Aura_GC
	VERSION 0.0.1
	DESCRIPTION "Aura Ground Control"
	LANGUAGES C CXX
)

add_executable(aura_gc
	src/main.c
)

add_subdirectory(../common)

target_include_directories(aura_gc PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/inc
}
