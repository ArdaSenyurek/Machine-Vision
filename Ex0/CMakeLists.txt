cmake_minimum_required(VERSION 3.10)

# Project name
project(exercise_0)

# ==== CONFIG ====
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optional toggle shown in CMake output
set(MAGIC_TOGGLE True CACHE BOOL "Some toggable")

if(${MAGIC_TOGGLE})
    message(STATUS "Magic Toggle is on.")
else()
    message(STATUS "Magic Toggle is off.")
endif()

# ==== LIBRARY ====
# Static library built from lib/algo.cpp and lib/algo.h
set(LIB_FILES
    lib/algo.cpp
    lib/algo.h
)

add_library(lib STATIC ${LIB_FILES})

# ==== EIGEN ====
# Use the local Eigen headers (header-only library)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/lib/eigen-5.0.0)
message(STATUS "Using local Eigen from lib/eigen-5.0.0")

# ==== EXECUTABLE ====
set(SOURCE_FILES
    main.cpp
)

set(HEADER_FILES
    util.h
    constants.h
)

add_executable(app ${SOURCE_FILES} ${HEADER_FILES})

# Add the lib folder to includes so #include "algo.h" etc. works
target_include_directories(app PUBLIC lib)

# Link our static library to the app (Eigen doesn’t need linking)
target_link_libraries(app lib)