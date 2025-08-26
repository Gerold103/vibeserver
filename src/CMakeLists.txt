add_library(vibeserver
  vibeserver/server.cpp
  vibeserver/client.cpp
  vibeserver/request.cpp
  vibeserver/request_beast.cpp
  vibeserver/response.cpp
  vibeserver/logging.cpp
)

target_include_directories(vibeserver
  PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(vibeserver
    Boost::headers
    Boost::asio
    Boost::beast
)

# Create interface library for header-only components
add_library(vibeserver_headers INTERFACE)
target_include_directories(vibeserver_headers
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(vibeserver_headers
  INTERFACE
    Boost::headers
)

# Installation rules
install(TARGETS vibeserver vibeserver_headers
  EXPORT vibeserver-targets
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION bin
  INCLUDES DESTINATION include
)

install(DIRECTORY ${CMAKE_SOURCE_DIR}/include/
  DESTINATION include
  FILES_MATCHING PATTERN "*.hpp"
)
