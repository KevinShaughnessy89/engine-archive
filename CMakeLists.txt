# Specify the minimum version of CMake required
cmake_minimum_required(VERSION 3.10)

add_compile_options(-w)

# Define project name and version
project("The Engine" VERSION 0.0.1)

# Set policies
cmake_policy(SET CMP0072 NEW)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add source files
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# Set paths
set(STBI_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/internal/stbi")
set(FMOD_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/internal/fmod/api/core/" CACHE PATH "FMOD root directory")
set(FMOD_INCLUDE_DIR "${FMOD_ROOT_DIR}/include/")
set(FMOD_LIBRARY_DIR "${FMOD_ROOT_DIR}/lib/x86_64/")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/")# Create executable

add_executable(The_Engine ${SOURCES})

target_precompile_headers(The_Engine 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PrecompiledHeader.h
)

# Build optimizations
set(CMAKE_DEPENDS_IN_PROJECT_ONLY ON)
set_target_properties(The_Engine PROPERTIES UNITY_BUILD ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set_target_properties(The_Engine PROPERTIES COMPILE_FLAGS "-MD -MT $@ -MF ${CMAKE_CURRENT_BINARY_DIR}/$*.d")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/*.d)
function(add_custom_dependency_tracking target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E touch_nocreate ${CMAKE_CURRENT_BINARY_DIR}/${target}_deps_timestamp
    )
endfunction()
add_custom_dependency_tracking(The_Engine)

find_program(CCACHE_PROGRAM ccache)

if(CCACHE_PROGRAM)
    message(STATUS "Found ccache: ${CCACHE_PROGRAM}")
    set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE "${CCACHE_PROGRAM}")
    set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK "${CCACHE_PROGRAM}")
else()
    message(STATUS "ccache not found. Consider installing it for faster rebuilds.")
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(assimp REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)
find_package(Eigen3 REQUIRED)

find_library(FMOD_LIBRARY
    NAMES fmod fmodex64
    PATHS ${FMOD_LIBRARY_DIR}
    NO_DEFAULT_PATH
)

# Include directories
target_include_directories(The_Engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
        ${CMAKE_CURRENT_SOURCE_DIR}/src/
        ${CMAKE_CURRENT_SOURCE_DIR}/internal/
    PRIVATE
        ${FMOD_INCLUDE_DIR}
        ${STBI_INCLUDE_PATH}
)

# Link libraries
target_link_libraries(The_Engine
    PRIVATE
        OpenGL::GL
        glfw
        assimp::assimp
        GLEW::GLEW
        ${FMOD_LIBRARY}
        glm::glm
        Eigen3::Eigen
        GLEW::GLEW
        ${FMOD_LIBRARY}
        ${CMAKE_DL_LIBS}
)
