cmake_minimum_required(VERSION 3.16)
project(dds2png VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(directxtex CONFIG REQUIRED)

add_executable(dds2png main.cpp)
target_link_libraries(dds2png PRIVATE Microsoft::DirectXTex)
