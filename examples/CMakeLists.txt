add_executable(simple_server simple_server.cpp)
target_link_libraries(simple_server PRIVATE vibeserver)
target_include_directories(simple_server PRIVATE ${Boost_INCLUDE_DIRS})

add_executable(simple_client simple_client.cpp)
target_link_libraries(simple_client PRIVATE vibeserver)
target_include_directories(simple_client PRIVATE ${Boost_INCLUDE_DIRS})
