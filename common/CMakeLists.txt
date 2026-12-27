set(SOURCES src/log.c)
list(APPEND SOURCES src/status.c)
list(APPEND SOURCES src/aura_config.c)
list(APPEND SOURCES src/aura_crypto.c)
list(APPEND SOURCES src/aura_proto.c)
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

if(AURA_TARGET STREQUAL "host" AND
   CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" AND
   NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    option(AURA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors on host builds" ON)
    set(aura_host_warning_flags -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(AURA_WARNINGS_AS_ERRORS)
        list(APPEND aura_host_warning_flags -Werror)
    endif()
    target_compile_options(common PRIVATE ${aura_host_warning_flags})
endif()

if(BUILD_TESTING)
    add_executable(test_aura_config tests/test_aura_config.c)
    target_link_libraries(test_aura_config PRIVATE common)
    add_test(NAME test_aura_config COMMAND test_aura_config)

    add_executable(test_log tests/test_log.c)
    target_link_libraries(test_log PRIVATE common)
    add_test(NAME test_log COMMAND test_log)

    add_executable(test_aura_proto tests/test_aura_proto.c)
    target_link_libraries(test_aura_proto PRIVATE common)
    add_test(NAME test_aura_proto COMMAND test_aura_proto)

    if(DEFINED aura_host_warning_flags)
        target_compile_options(test_aura_config PRIVATE ${aura_host_warning_flags})
        target_compile_options(test_log PRIVATE ${aura_host_warning_flags})
        target_compile_options(test_aura_proto PRIVATE ${aura_host_warning_flags})
    endif()
endif()
