cmake_minimum_required(VERSION 3.20)
project(SocialPlatform VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Drogon framework
find_package(Drogon REQUIRED)
find_package(PostgreSQL REQUIRED)
find_package(hiredis REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(Boost REQUIRED COMPONENTS system thread regex)

# Include directories
include_directories(
    include
    include/models
    include/services
    include/middleware
    include/config
    ${Drogon_INCLUDE_DIRS}
    ${PostgreSQL_INCLUDE_DIRS}
    ${hiredis_INCLUDE_DIRS}
    ${OPENSSL_INCLUDE_DIR}
    ${Boost_INCLUDE_DIRS}
)

# Source files
file(GLOB_RECURSE SOURCES
    src/*.cpp
    src/models/*.cpp
    src/services/*.cpp
    src/middleware/*.cpp
    src/routes/*.cpp
)

# Create executable
add_executable(social_platform ${SOURCES})

# Link libraries
target_link_libraries(social_platform
    ${Drogon_LIBRARIES}
    ${PostgreSQL_LIBRARIES}
    ${hiredis_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${ZLIB_LIBRARIES}
    ${Boost_LIBRARIES}
    pthread
)

# Install
install(TARGETS social_platform DESTINATION bin)

# Testing
enable_testing()
find_package(GTest REQUIRED)
add_subdirectory(tests)