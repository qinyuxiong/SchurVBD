# external/glad/CMakeLists.txt
cmake_minimum_required(VERSION 3.15)

project(glad LANGUAGES C)

# 创建GLAD静态库
add_library(glad STATIC src/glad.c)

# 设置包含目录
target_include_directories(glad PUBLIC include)

# 禁用警告（可选，GLAD代码通常很干净）
if (MSVC)
    target_compile_options(glad PRIVATE /W0)
else()
    target_compile_options(glad PRIVATE -w)
endif()