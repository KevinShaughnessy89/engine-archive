# Specify the minimum version of CMake required
cmake_minimum_required(VERSION 3.10)

add_compile_options(-w)
add_compile_options(-fdiagnostics-color=always)
add_compile_options(-fsanitize=address -g)
add_link_options(-fsanitize=address)

# Define project name and version
project("engine" VERSION 0.0.0)

# Set policies
cmake_policy(SET CMP0072 NEW)

# Set C++ standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS False)

# Set build type
set(CMAKE_BUILD_TYPE Debug)

# Add source files
file(GLOB_RECURSE SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

# Exclude the QuickHull/Tests directory
file(GLOB_RECURSE TO_REMOVE 
     "${CMAKE_SOURCE_DIR}/src/collision/QuickHull/*.cpp"
)

# Remove the unwanted files
list(REMOVE_ITEM SOURCES ${TO_REMOVE})

# Add specific files from the excluded directory if needed
list(APPEND SOURCES "${CMAKE_SOURCE_DIR}/src/collision/QuickHull/QuickHull.cpp")
list(APPEND SOURCES "${CMAKE_SOURCE_DIR}/external/stbi/stbi_define.cpp")

# Set paths
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)
set(IMGUI_BACKENDS_DIR ${IMGUI_DIR}/backends)
set(STBI_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/external/stbi")
set(FMOD_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/fmod/api/core/" CACHE PATH "FMOD root directory")
set(FMOD_INCLUDE_DIR "${FMOD_ROOT_DIR}/include/")
set(FMOD_LIBRARY_DIR "${FMOD_ROOT_DIR}/lib/x86_64/")
set(AI_INFER_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/ai/rust/src")
set(AI_INFER_LIB "${CMAKE_CURRENT_SOURCE_DIR}/src/ai/rust/ai_infer/target/release")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules/")

# Collect all ImGui .cpp files (excluding demo if you don't want it)
file(GLOB IMGUI_SOURCES
    ${IMGUI_DIR}/*.cpp
    ${IMGUI_BACKENDS_DIR}/imgui_impl_glfw.cpp
    ${IMGUI_BACKENDS_DIR}/imgui_impl_opengl3.cpp
)

# Create ImGui library with proper include directories
add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui 
    PUBLIC
        ${IMGUI_DIR}
        ${IMGUI_BACKENDS_DIR}
)

# Create executable
add_executable(engine ${SOURCES})

target_precompile_headers(engine 
    PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PrecompiledHeader.hpp
)

# Build optimizations
set(CMAKE_DEPENDS_IN_PROJECT_ONLY OFF)
set_target_properties(engine PROPERTIES UNITY_BUILD OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/*.d)

# Enable dependency generation
set_target_properties(engine PROPERTIES
  COMPILE_FLAGS "-MMD -MP"
)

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
find_package(mimalloc REQUIRED)

find_library(FMOD_LIBRARY
    NAMES fmod fmodex64
    PATHS ${FMOD_LIBRARY_DIR}
    NO_DEFAULT_PATH
)

# Include directories
target_include_directories(engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include/
        ${CMAKE_CURRENT_SOURCE_DIR}/src/
        ${CMAKE_CURRENT_SOURCE_DIR}/external/
        ${AI_INFER_SRC}/

    PRIVATE
        ${FMOD_INCLUDE_DIR}
        ${STBI_INCLUDE_PATH}
)

# Link libraries
target_link_libraries(engine
    PRIVATE
        OpenGL::GL
        glfw
        assimp::assimp
        imgui
        mimalloc
        GLEW::GLEW
        glm::glm
        Eigen3::Eigen
        ${AI_INFER_LIB}/libengine_ai.so
        ${FMOD_LIBRARY}
        ${CMAKE_DL_LIBS}
)