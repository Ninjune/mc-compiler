cmake_minimum_required(VERSION 4.1)
project(mc-compiler LANGUAGES CXX)

option(BUILD_GRAPHVIZ "Build graphviz" OFF)

if(BUILD_GRAPHVIZ)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GVC REQUIRED libgvc libcgraph)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_executable(mcc ${SOURCES})

# 2. Pass it to the compiler as a preprocessor macro
if(BUILD_GRAPHVIZ)
    target_compile_definitions(mcc PRIVATE BUILD_GRAPHVIZ)

    target_include_directories(mcc PRIVATE ${GVC_INCLUDE_DIRS})
    target_link_libraries(mcc PRIVATE ${GVC_LIBRARIES})

    target_include_directories(mcc PRIVATE ${CGRAPH_INCLUDE_DIRS})
    target_link_libraries(mcc PRIVATE ${CGRAPH_LIBRARIES})
endif()

# -fsanitize=address
target_compile_options(mcc PRIVATE -Wall -Wextra -O2 -g)
target_link_options(mcc PRIVATE -Wall -Wextra -O2 -g)
