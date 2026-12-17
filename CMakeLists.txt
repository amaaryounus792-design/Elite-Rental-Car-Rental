cmake_minimum_required(VERSION 3.15)
project(EliteRentalCarRental CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)
include_directories(backend)

file(GLOB_RECURSE BACKEND_SOURCES
    backend/*.cpp
)

add_executable(elite_server ${BACKEND_SOURCES})

if(WIN32)
    target_link_libraries(elite_server ws2_32)
endif()