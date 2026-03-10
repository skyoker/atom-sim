cmake_minimum_required(VERSION 3.10)
project(ATOM-SIM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add executable
add_executable(openglcppviewer
    main.cpp
    atom_engine.cpp
    atom_engine.hpp
)

# Include directories
target_include_directories(openglcppviewer PRIVATE
    ${OPENGL_INCLUDE_DIR}
    ${GLEW_INCLUDE_DIRS}
    ${FREETYPE_INCLUDE_DIRS}
    include
)
set(CMAKE_BUILD_TYPE Debug)

# Link libraries
target_link_libraries(openglcppviewer PRIVATE
    OpenGL::GL
    GLEW::GLEW
    glfw
    ${FREETYPE_LIBRARIES}
)