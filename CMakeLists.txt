cmake_minimum_required(VERSION 3.20)
project(git LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Add all header files from the 'include' folder
file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

# Add all source files from the 'src' folder, including implementation files
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(git ${PROJECT_SOURCES})

# Include the 'include' folder for header files
target_include_directories(git
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# Define the PROJECT_ROOT path for use in your C++ code
target_compile_definitions(git PRIVATE PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")

# OpenSSL and ZLIB linking
find_package(OpenSSL REQUIRED)
target_link_libraries(git PRIVATE OpenSSL::Crypto)

find_package(ZLIB REQUIRED)
target_link_libraries(git PRIVATE ZLIB::ZLIB)
