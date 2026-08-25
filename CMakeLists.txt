cmake_minimum_required(VERSION 3.20)
project(queuectl LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate MySQL installation
if(DEFINED ENV{MYSQL_DIR})
    set(MYSQL_DIR "$ENV{MYSQL_DIR}")
elseif(EXISTS "C:/Program Files/MySQL/MySQL Server 26.7")
    set(MYSQL_DIR "C:/Program Files/MySQL/MySQL Server 26.7")
elseif(EXISTS "C:/Program Files/MySQL/MySQL Server 8.0")
    set(MYSQL_DIR "C:/Program Files/MySQL/MySQL Server 8.0")
else()
    message(STATUS "Searching for MySQL in default system locations...")
endif()

if(MYSQL_DIR)
    message(STATUS "Using MySQL directory: ${MYSQL_DIR}")
    include_directories("${MYSQL_DIR}/include")
    link_directories("${MYSQL_DIR}/lib")
endif()

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(queuectl ${SOURCES})

target_link_libraries(queuectl PRIVATE libmysql)

# On Windows, copy libmysql.dll to build directory
if(WIN32 AND MYSQL_DIR)
    add_custom_command(TARGET queuectl POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${MYSQL_DIR}/lib/libmysql.dll"
        $<TARGET_FILE_DIR:queuectl>
    )
endif()

