cmake_minimum_required(VERSION 3.21)
project(Izanagi VERSION 0.1.0 LANGUAGES CXX)

if(NOT NEBBIE_GIT_SHA)
  find_package(Git QUIET)
  if(GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
    execute_process(
      COMMAND "${GIT_EXECUTABLE}" rev-parse --short HEAD
      WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
      OUTPUT_VARIABLE NEBBIE_GIT_SHA
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
  endif()
endif()
if(NOT NEBBIE_GIT_SHA)
  set(NEBBIE_GIT_SHA "dev")
endif()

string(TIMESTAMP NEBBIE_BUILD_TIMESTAMP UTC)

configure_file(
  "${CMAKE_SOURCE_DIR}/cmake/version.hpp.in"
  "${CMAKE_BINARY_DIR}/generated/version.hpp"
  @ONLY
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# MSVC senza /utf-8 interpreta i sorgenti UTF-8 con la code page di sistema:
# U'à' diventa "too many characters in constant" (C2015).
if(MSVC)
  add_compile_options(/utf-8)
endif()
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(IZANAGI_BUILD_TESTS "Build smoke tests" ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core Network)

add_subdirectory(core)
add_subdirectory(app)

if(IZANAGI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

install(TARGETS izanagi RUNTIME DESTINATION bin BUNDLE DESTINATION .)
install(DIRECTORY catalogs/ DESTINATION share/izanagi/catalogs)
install(DIRECTORY sample/ DESTINATION share/izanagi/sample)
