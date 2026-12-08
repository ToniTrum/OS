cmake_minimum_required(VERSION 3.15)
project(lab4 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(COMMON_SOURCES
    main.c

    src/app/print_usage.c
    src/app/parse_args.c
    src/app/parse_temperature.c
    src/app/run.c

    src/aggregator/init.c
    src/aggregator/push.c
    src/aggregator/close.c
    
    src/logger/write_header.c
    src/logger/parse_epoch.c
    src/logger/open.c
    src/logger/append.c
    src/logger/finalize.c
)

if (WIN32)
    set(PLATFORM_SOURCES
        windows/clock_get_local.c
        
        windows/serial/open.c
        windows/serial/read_line.c
        windows/serial/close.c
        
        windows/signals/init.c
        windows/signals/stop_requested.c
    )
else ()
    set(PLATFORM_SOURCES
        posix/clock_get_local.c
        
        posix/serial/open.c
        posix/serial/read_line.c
        posix/serial/close.c
        
        posix/signals/init.c
        posix/signals/stop_requested.c
    )
endif ()

add_executable(lab4 ${COMMON_SOURCES} ${PLATFORM_SOURCES})

target_include_directories(lab4 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (MSVC)
    target_compile_options(lab4 PRIVATE /W4)
else ()
    target_compile_options(lab4 PRIVATE -Wall -Wextra -Wpedantic)
endif ()

if (NOT WIN32)
    target_compile_definitions(lab4 PRIVATE _POSIX_C_SOURCE=200809L)
endif ()