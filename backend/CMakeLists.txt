cmake_minimum_required(VERSION 3.14)
project(CloudZipBackend CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find threads
find_package(Threads REQUIRED)

# Find OpenSSL for Crow
find_package(OpenSSL REQUIRED)

# Find Asio (required by Crow)
find_path(ASIO_INCLUDE_DIR asio.hpp)
if (ASIO_INCLUDE_DIR)
    message(STATUS "Found Asio: ${ASIO_INCLUDE_DIR}")
    include_directories(${ASIO_INCLUDE_DIR})
else()
    message(FATAL_ERROR "Asio not found. Please brew install asio")
endif()

# Fetch Crow
include(FetchContent)
FetchContent_Declare(
  Crow
  GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
  GIT_TAG v1.2.1
)
FetchContent_MakeAvailable(Crow)

# Use macOS homebrew MySQL client
set(MYSQL_PREFIX "/opt/homebrew/opt/mysql")
include_directories(${MYSQL_PREFIX}/include/mysql)
link_directories(${MYSQL_PREFIX}/lib)

add_executable(cloudzip_server src/main.cpp src/huffman.cpp src/database.cpp)
target_link_libraries(cloudzip_server PRIVATE Threads::Threads OpenSSL::SSL OpenSSL::Crypto mysqlclient)
target_include_directories(cloudzip_server PRIVATE src)
