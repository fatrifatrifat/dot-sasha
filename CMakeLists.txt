cmake_minimum_required(VERSION 3.25)

project(dot-sasha
  VERSION 0.1.0
  DESCRIPTION "A git-like prototype (objects/refs/index) in modern C++"
  LANGUAGES CXX
)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(DOT_SASHA_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/include")
set(DOT_SASHA_SRC_DIR     "${PROJECT_SOURCE_DIR}/src")

option(DOT_SASHA_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(DOT_SASHA_ENABLE_SANITIZERS  "Enable ASan/UBSan (Clang/GCC)" OFF)
option(DOT_SASHA_ENABLE_LTO         "Enable link-time optimization (Release-ish)" OFF)
option(DOT_SASHA_USE_OPENSSL_HASH   "Use OpenSSL EVP for SHA1/SHA256" ON)
option(DOT_SASHA_BUILD_TESTS        "Build tests" OFF)

set(DOT_SASHA_CXX_STANDARD 23 CACHE STRING "C++ standard (20 or 23)")
set_property(CACHE DOT_SASHA_CXX_STANDARD PROPERTY STRINGS 20 23)

find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

if(DOT_SASHA_USE_OPENSSL_HASH)
  find_package(OpenSSL REQUIRED)
endif()

function(dot_sasha_apply_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    if(DOT_SASHA_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic
      -Wconversion -Wsign-conversion
      -Wshadow -Wnon-virtual-dtor
      -Woverloaded-virtual -Wnull-dereference
    )
    if(DOT_SASHA_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

function(dot_sasha_enable_sanitizers target)
  if(DOT_SASHA_ENABLE_SANITIZERS AND (CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU"))
    target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
  endif()
endfunction()

function(dot_sasha_enable_lto target)
  if(DOT_SASHA_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_ok OUTPUT ipo_err)
    if(ipo_ok)
      set_property(TARGET ${target} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    else()
      message(WARNING "LTO requested but not supported: ${ipo_err}")
    endif()
  endif()
endfunction()

function(dot_sasha_setup_target target)
  target_compile_features(${target} PUBLIC cxx_std_${DOT_SASHA_CXX_STANDARD})
  set_target_properties(${target} PROPERTIES
    CXX_STANDARD ${DOT_SASHA_CXX_STANDARD}
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
  )

  target_include_directories(${target}
    PUBLIC
      $<BUILD_INTERFACE:${DOT_SASHA_INCLUDE_DIR}>
      $<INSTALL_INTERFACE:include>
  )

  dot_sasha_apply_warnings(${target})
  dot_sasha_enable_sanitizers(${target})
  dot_sasha_enable_lto(${target})
endfunction()

file(GLOB_RECURSE DS_PLUMBING_SOURCES   CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/plumbing/*.cpp")
file(GLOB_RECURSE DS_OBJECTS_SOURCES    CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/objects/*.cpp")
file(GLOB_RECURSE DS_STORAGE_SOURCES    CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/storage/*.cpp")
file(GLOB_RECURSE DS_INDEX_SOURCES      CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/index/*.cpp")
file(GLOB_RECURSE DS_REFS_SOURCES       CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/refs/*.cpp")
file(GLOB_RECURSE DS_ALGO_SOURCES       CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/algorithms/*.cpp")
file(GLOB_RECURSE DS_CORE_SOURCES       CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/core/*.cpp")
file(GLOB_RECURSE DS_PORCELAIN_SOURCES  CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/porcelain/*.cpp")
file(GLOB_RECURSE DS_APP_SOURCES        CONFIGURE_DEPENDS "${DOT_SASHA_SRC_DIR}/app/*.cpp")

add_library(dot_sasha_plumbing STATIC ${DS_PLUMBING_SOURCES})
dot_sasha_setup_target(dot_sasha_plumbing)
target_link_libraries(dot_sasha_plumbing PUBLIC ZLIB::ZLIB)

if(DOT_SASHA_USE_OPENSSL_HASH)
  target_compile_definitions(dot_sasha_plumbing PUBLIC DOT_SASHA_USE_OPENSSL_HASH=1)
  target_link_libraries(dot_sasha_plumbing PUBLIC OpenSSL::Crypto)
else()
  target_compile_definitions(dot_sasha_plumbing PUBLIC DOT_SASHA_USE_OPENSSL_HASH=0)
endif()

add_library(dot_sasha_objects STATIC ${DS_OBJECTS_SOURCES})
dot_sasha_setup_target(dot_sasha_objects)
target_link_libraries(dot_sasha_objects PUBLIC dot_sasha_plumbing)

add_library(dot_sasha_storage STATIC ${DS_STORAGE_SOURCES})
dot_sasha_setup_target(dot_sasha_storage)
target_link_libraries(dot_sasha_storage PUBLIC dot_sasha_objects dot_sasha_plumbing)

add_library(dot_sasha_index STATIC ${DS_INDEX_SOURCES})
dot_sasha_setup_target(dot_sasha_index)
target_link_libraries(dot_sasha_index PUBLIC dot_sasha_objects dot_sasha_storage dot_sasha_plumbing)

add_library(dot_sasha_refs STATIC ${DS_REFS_SOURCES})
dot_sasha_setup_target(dot_sasha_refs)
target_link_libraries(dot_sasha_refs PUBLIC dot_sasha_plumbing dot_sasha_storage)

add_library(dot_sasha_algorithms STATIC ${DS_ALGO_SOURCES})
dot_sasha_setup_target(dot_sasha_algorithms)
target_link_libraries(dot_sasha_algorithms PUBLIC
  dot_sasha_objects
  dot_sasha_storage
  dot_sasha_index
  dot_sasha_refs
  dot_sasha_plumbing
  Threads::Threads
)

add_library(dot_sasha_core STATIC ${DS_CORE_SOURCES})
dot_sasha_setup_target(dot_sasha_core)
target_link_libraries(dot_sasha_core PUBLIC
  dot_sasha_algorithms
  dot_sasha_refs
  dot_sasha_index
  dot_sasha_storage
  dot_sasha_objects
  dot_sasha_plumbing
  Threads::Threads
)

add_library(dot_sasha_porcelain STATIC ${DS_PORCELAIN_SOURCES})
dot_sasha_setup_target(dot_sasha_porcelain)
target_link_libraries(dot_sasha_porcelain PUBLIC dot_sasha_core)

add_executable(dot-sasha ${DS_APP_SOURCES})
dot_sasha_setup_target(dot-sasha)
target_link_libraries(dot-sasha PRIVATE dot_sasha_porcelain)

set_target_properties(dot-sasha PROPERTIES OUTPUT_NAME "dot-sasha")

include(GNUInstallDirs)
install(TARGETS dot-sasha
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY "${DOT_SASHA_INCLUDE_DIR}/"
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

if(DOT_SASHA_BUILD_TESTS)
  enable_testing()
  message(STATUS "DOT_SASHA_BUILD_TESTS=ON (add your test runner under /tests and wire it here)")
endif()
