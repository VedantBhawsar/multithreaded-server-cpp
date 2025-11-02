cmake_minimum_required(VERSION 3.10)
project(MultithreadedServerCpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# Find MongoDB C++ Driver
pkg_check_modules(LIBMONGOCXX REQUIRED libmongocxx)
pkg_check_modules(LIBBSONCXX REQUIRED libbsoncxx)

# Include directories
include_directories(${LIBMONGOCXX_INCLUDE_DIRS})
include_directories(${LIBBSONCXX_INCLUDE_DIRS})

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${LIBMONGOCXX_CFLAGS_OTHER}")

# Main server executable
add_executable(threadpool_server main.cpp)
target_link_libraries(threadpool_server 
    ${LIBMONGOCXX_LIBRARIES} 
    ${LIBBSONCXX_LIBRARIES} 
    Threads::Threads
)

# Database example executable
add_executable(db_example database_example.cpp)
target_link_libraries(db_example 
    ${LIBMONGOCXX_LIBRARIES} 
    ${LIBBSONCXX_LIBRARIES}
)

# Link directories
link_directories(${LIBMONGOCXX_LIBRARY_DIRS})
link_directories(${LIBBSONCXX_LIBRARY_DIRS})
