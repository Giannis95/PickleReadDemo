cmake_minimum_required(VERSION 3.18) #This is because this is the minimum version that supports "FindPython3".

project(
    pickle_read
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(
    Python3
    REQUIRED
    COMPONENTS Interpreter Development
)

add_executable(
    read_pickle
    source/main.cpp
)

target_link_libraries(
    read_pickle
    PRIVATE
    Python3::Python
)

message(STATUS "Python executable: ${Python3_EXECUTABLE}")
message(STATUS "Python version: ${Python3_VERSION}")
message(STATUS "Python include directories: ${Python3_INCLUDE_DIRS}")
message(STATUS "Python libraries: ${Python3_LIBRARIES}")