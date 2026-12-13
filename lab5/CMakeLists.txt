cmake_minimum_required(VERSION 3.15)
project(lab5 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(COMMON_SOURCES
    src/fs/dir_list_free.c
    src/fs/join_path.c
    src/fs/format_size.c
    
    src/net/send_all.c
    src/net/recv_line.c
    
    src/protocol/parse_uri.c
    src/protocol/validate_path.c
    src/protocol/url_encode.c
    src/protocol/html_escape.c
)

if (WIN32)
    set(PLATFORM_SOURCES
        windows/fs/file_size.c
        windows/fs/list_dir.c
        windows/fs/default_save_dir.c
        
        windows/net/init.c
        windows/net/cleanup.c
        windows/net/listen.c
        windows/net/accept.c
        windows/net/connect.c
        windows/net/send.c
        windows/net/recv.c
        windows/net/close.c
        
        windows/signals/init.c
        windows/signals/stop_requested.c
        
        windows/thread_spawn_detached.c
    )
else ()
    set(PLATFORM_SOURCES
        posix/fs/file_size.c
        posix/fs/list_dir.c
        posix/fs/default_save_dir.c
        
        posix/net/init.c
        posix/net/cleanup.c
        posix/net/listen.c
        posix/net/accept.c
        posix/net/connect.c
        posix/net/send.c
        posix/net/recv.c
        posix/net/close.c
        
        posix/signals/init.c
        posix/signals/stop_requested.c
        
        posix/thread_spawn_detached.c
    )
endif ()

add_library(lab5_common STATIC ${COMMON_SOURCES} ${PLATFORM_SOURCES})

target_include_directories(lab5_common
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (WIN32)
    target_link_libraries(lab5_common PUBLIC ws2_32)
else ()
    find_package(Threads REQUIRED)
    target_link_libraries(lab5_common PUBLIC Threads::Threads)
    target_compile_definitions(lab5_common PUBLIC
        _POSIX_C_SOURCE=200809L
        _FILE_OFFSET_BITS=64
    )
endif ()

add_executable(lab5_server
    src/server/main.c
    src/server/print_usage.c
    src/server/parse_args.c
    src/server/handle_http.c
    src/server/handle_myprot.c
    src/server/handle_client.c
    src/server/run.c
)
target_include_directories(lab5_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(lab5_server PRIVATE lab5_common)

add_executable(lab5_client
    src/client/main.c
    src/client/print_usage.c
    src/client/parse_args.c
    src/client/download.c
    src/client/run.c
)
target_include_directories(lab5_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(lab5_client PRIVATE lab5_common)

foreach (target lab5_common lab5_server lab5_client)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else ()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif ()
endforeach ()