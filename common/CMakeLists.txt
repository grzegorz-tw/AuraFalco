set(SOURCES src/log.c)
list(APPEND SOURCES src/status.c)
list(APPEND SOURCES src/aura_config.c)
# list(APPEND SOURCES abc.c)

add_library(common STATIC 
	${SOURCES}
)

target_include_directories(common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_compile_features(common PUBLIC
    c_std_11
)
