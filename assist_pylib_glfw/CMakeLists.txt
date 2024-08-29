cmake_minimum_required(VERSION 3.5)
project(assist_pylib_glfw)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
        "src/*.h"
        "src/*.inl"
        )

file(GLOB_RECURSE SOURCE_FILES
        "src/*.cpp"
        )

find_package(assist_core REQUIRED)
find_package(assist_glfw REQUIRED)
find_package(assist_pylib REQUIRED)
find_package(imgui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_pylib assist_glfw imgui)

assist_create_autoload(${PROJECT_NAME}
    assist_glfw
    assist_pylib
)
            
