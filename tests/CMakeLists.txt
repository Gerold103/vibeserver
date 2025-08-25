include(GoogleTest)

add_executable(vibeserver_tests
  server_test.cpp
  client_test.cpp
  request_test.cpp
  response_test.cpp
)

target_link_libraries(vibeserver_tests
  PRIVATE
    vibeserver
    gtest_main
    gmock_main
)

target_include_directories(vibeserver_tests
  PRIVATE
    ${Boost_INCLUDE_DIRS}
)

gtest_discover_tests(vibeserver_tests)
