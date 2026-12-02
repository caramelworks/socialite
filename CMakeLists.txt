cmake_minimum_required(VERSION 3.24)
project(caramel_socialite VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Caramel CONFIG REQUIRED)

add_library(caramel_socialite INTERFACE)
target_include_directories(caramel_socialite INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(caramel_socialite INTERFACE Caramel::caramel)
add_library(Caramel::socialite ALIAS caramel_socialite)

include(CTest)
if(BUILD_TESTING)
  add_executable(socialite_unit tests/socialite.cpp)
  target_link_libraries(socialite_unit PRIVATE caramel_socialite)
  target_compile_options(socialite_unit PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME socialite_unit COMMAND socialite_unit)
endif()

install(TARGETS caramel_socialite EXPORT CaramelSocialiteTargets)
install(DIRECTORY include/ DESTINATION include)
install(EXPORT CaramelSocialiteTargets NAMESPACE Caramel::
  DESTINATION lib/cmake/CaramelSocialite)
