include(FetchContent)

# Boost libraries
set(BOOST_VERSION 1.89.0)
string(REPLACE "." "_" BOOST_VERSION_UNDERSCORED ${BOOST_VERSION})
set(BOOST_URL "https://github.com/boostorg/boost/releases/download/boost-${BOOST_VERSION}/boost-${BOOST_VERSION}-cmake.tar.gz")

FetchContent_Declare(
  Boost
  URL ${BOOST_URL}
  URL_HASH SHA256=954a01219bf818c7fb850fa610c2c8c71a4fa28fa32a1900056bcb6ff58cf908
)

# GoogleTest
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)

# Fetch dependencies
set(FETCHCONTENT_QUIET OFF)
FetchContent_MakeAvailable(Boost googletest)

# Get Boost source directory
FetchContent_GetProperties(Boost SOURCE_DIR BOOST_SOURCE_DIR)

# Set Boost include directories
set(Boost_INCLUDE_DIRS ${BOOST_SOURCE_DIR})
