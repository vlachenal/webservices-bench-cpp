# Copyright © 2017 Vincent Lachenal
# This work is free. You can redistribute it and/or modify it under the
# terms of the Do What The Fuck You Want To Public License, Version 2,
# as published by Sam Hocevar. See the COPYING file for more details.
cmake_minimum_required(VERSION 3.25)
project(webservices-bench-cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(WSBENCH_BUILD_TESTS "Build unit tests" ON)

include(GNUInstallDirs)

# Dependencies +
# AnCH framework (cmake --install of anch-framework, CMAKE_PREFIX_PATH=<prefix> when not installed in a system directory)
find_package(Anch 0.4 REQUIRED)
foreach(target anch::rest-server anch::rest-nginx anch::rest-thrift anch::codec-json anch::codec-protobuf anch::sql anch::sqlite)
  if(NOT TARGET ${target})
    message(FATAL_ERROR "${target} is missing: AnCH framework has to be built with REST (nginx, Thrift, Protocol Buffers) and SQLite3 support")
  endif()
endforeach()
# anch-framework after 0.4.0 (#76): nginx C ABI header installed, SQLite3 database creation and busy timeout
get_target_property(ANCH_INCLUDE_DIRS anch::rest-nginx INTERFACE_INCLUDE_DIRECTORIES)
find_file(ANCH_NGINX_ABI_HEADER rest/anch_rest_nginx.h PATHS ${ANCH_INCLUDE_DIRS} NO_DEFAULT_PATH)
if(NOT ANCH_NGINX_ABI_HEADER)
  message(FATAL_ERROR "AnCH framework is too old: master after 0.4.0 (pull request #76) is required")
endif()
find_package(Protobuf CONFIG REQUIRED)
find_package(Thrift CONFIG REQUIRED)
find_package(Boost CONFIG REQUIRED)
find_program(THRIFT_COMPILER thrift REQUIRED)
# Dependencies -

# Generated sources +
set(GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GEN_DIR})

# Thrift: thrift/customer.thrift ; templates option: structures and processors are templates on the protocol type,
# processors instantiated on the concrete protocols of anch-codec-thrift call them without virtual call per value
set(THRIFT_SOURCES ${GEN_DIR}/customer_types.cpp ${GEN_DIR}/CustomerService.cpp ${GEN_DIR}/StatsService.cpp)
add_custom_command(
  OUTPUT ${THRIFT_SOURCES}
  BYPRODUCTS ${GEN_DIR}/customer_types.h ${GEN_DIR}/CustomerService.h ${GEN_DIR}/StatsService.h
    ${GEN_DIR}/customer_types.tcc ${GEN_DIR}/CustomerService.tcc ${GEN_DIR}/StatsService.tcc
  COMMAND ${THRIFT_COMPILER} --gen cpp:no_skeleton,templates -out ${GEN_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/thrift/customer.thrift
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/thrift/customer.thrift
  COMMENT "Generate Thrift sources")

# Generated code is compiled without the project warnings
add_library(wsbench-api STATIC ${THRIFT_SOURCES} protobuf/customer.proto)
target_include_directories(wsbench-api SYSTEM PUBLIC ${GEN_DIR})
target_link_libraries(wsbench-api PUBLIC thrift::thrift Boost::headers protobuf::libprotobuf)
protobuf_generate(TARGET wsbench-api LANGUAGE cpp
  IMPORT_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/protobuf PROTOC_OUT_DIR ${GEN_DIR})
# Generated sources -

# Service library +
add_library(wsbench STATIC
  src/wsbench/application.cpp
  src/wsbench/customerBusiness.cpp
  src/wsbench/customerDAO.cpp
  src/wsbench/database.cpp
  src/wsbench/protobufApi.cpp
  src/wsbench/restApi.cpp
  src/wsbench/statisticsBusiness.cpp
  src/wsbench/statisticsCache.cpp
  src/wsbench/statisticsDAO.cpp
  src/wsbench/thriftApi.cpp)
target_include_directories(wsbench PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/inc)
target_link_libraries(wsbench PUBLIC
  wsbench-api
  anch::rest-server anch::rest-thrift anch::codec-json anch::codec-protobuf anch::codec-thrift
  anch::sql anch::conf anch::uuid anch::date)
target_compile_options(wsbench PUBLIC -Wall -Wextra -Werror -Wconversion -Wsign-conversion -Wshadow -Wnon-virtual-dtor -pedantic)
# Service library -

# nginx application: libwsbench-nginx.so, loaded by anch-rest nginx module (anch_rest_app directive) +
add_library(wsbench-nginx MODULE src/nginx.cpp)
target_link_libraries(wsbench-nginx PRIVATE wsbench anch::rest-nginx)
set_target_properties(wsbench-nginx PROPERTIES
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN ON
  INSTALL_RPATH_USE_LINK_PATH ON)
# SQLite driver is loaded by anch-sql with dlopen("libanch-sqlite.so"): find it next to AnCH libraries
get_target_property(ANCH_SQL_LOCATION anch::sql LOCATION)
get_filename_component(ANCH_LIB_DIR ${ANCH_SQL_LOCATION} DIRECTORY)
set_property(TARGET wsbench-nginx APPEND PROPERTY BUILD_RPATH ${ANCH_LIB_DIR})
set_property(TARGET wsbench-nginx APPEND PROPERTY INSTALL_RPATH ${ANCH_LIB_DIR})

install(TARGETS wsbench-nginx LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES conf/wsbench.ini DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/wsbench)
# nginx application -

# Tests +
if(WSBENCH_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()
# Tests -
