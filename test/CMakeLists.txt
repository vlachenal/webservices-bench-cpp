# Copyright © 2017 Vincent Lachenal
# This work is free. You can redistribute it and/or modify it under the
# terms of the Do What The Fuck You Want To Public License, Version 2,
# as published by Sam Hocevar. See the COPYING file for more details.
add_executable(wsbench-api-test testApi.cpp)
target_link_libraries(wsbench-api-test PRIVATE wsbench anch::ut)
configure_file(wsbench-test.ini ${CMAKE_CURRENT_BINARY_DIR}/wsbench-test.ini COPYONLY)

# Each test runs in its own process, on the same database file
foreach(test rest-create-get rest-list rest-errors protobuf thrift statistics)
  add_test(NAME wsbench-${test} COMMAND wsbench-api-test -t ${test} WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
  set_tests_properties(wsbench-${test} PROPERTIES RESOURCE_LOCK wsbench-db ENVIRONMENT "TZ=UTC")
endforeach()
