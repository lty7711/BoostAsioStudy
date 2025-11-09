cmake_minimum_required(VERSION 3.20)

project(myServer)

# 设置C++版本
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(./include)  # 包含当下目录下的通用头文件

add_subdirectory(src) # 先添加common库，因为他是公用库，需要他先编译完成
# 添加可执行文件



