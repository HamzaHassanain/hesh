cmake_minimum_required(VERSION 3.13)

project(HeshShell)

# Find the readline library using pkg-config first, then fallback
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(READLINE readline)
endif()

# If pkg-config didn't find it, try manual search
if(NOT READLINE_FOUND)
    find_path(READLINE_INCLUDE_DIR readline/readline.h)
    find_library(READLINE_LIBRARY NAMES readline)
    
    if(READLINE_INCLUDE_DIR AND READLINE_LIBRARY)
        set(READLINE_FOUND TRUE)
        set(READLINE_INCLUDE_DIRS ${READLINE_INCLUDE_DIR})
        set(READLINE_LIBRARIES ${READLINE_LIBRARY})
    endif()
endif()

file(GLOB_RECURSE SOURCE_FILES src/*.cpp src/*.hpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard


# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic -fsanitize=thread -g -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic -g -O0")

# set CMAKE_MAKE_PROGRAM
set(CMAKE_MAKE_PROGRAM "make")

add_executable(shell main.cpp ${SOURCE_FILES})

# Link readline if found
if(READLINE_FOUND)
    target_include_directories(shell PRIVATE ${READLINE_INCLUDE_DIRS})
    target_link_libraries(shell PRIVATE ${READLINE_LIBRARIES})
    message(STATUS "Readline found and linked")
else()
    message(WARNING "Readline not found, trying direct link...")
    # Try direct linking as fallback
    target_link_libraries(shell PRIVATE readline)
endif()


# PROJECT_SOURCE_DIR 

target_compile_definitions(hesh PRIVATE CPP_PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}/")