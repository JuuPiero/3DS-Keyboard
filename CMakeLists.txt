cmake_minimum_required(VERSION 3.15)
project(InputDeck3DS LANGUAGES CXX)

add_library(inputdeck STATIC source/panel.cpp source/framebuffer.cpp source/telex.cpp)
target_include_directories(inputdeck PUBLIC include)
target_compile_features(inputdeck PUBLIC cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_executable(inputdeck_test tests/panel_test.cpp)
    target_link_libraries(inputdeck_test PRIVATE inputdeck)
    add_test(NAME inputdeck_test COMMAND inputdeck_test)
endif()
