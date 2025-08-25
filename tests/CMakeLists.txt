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
    Boost::headers
)

gtest_discover_tests(vibeserver_tests)
