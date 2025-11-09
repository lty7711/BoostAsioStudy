cmake_minimum_required(VERSION 3.20)

project(synClientServer)

# 设置C++版本
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/common/include)  # 包含头文件

add_subdirectory(common) # 先添加common库，因为他是公用库，需要他先编译完成
add_subdirectory(client) # 这里client 和 server 谁先谁后都没关系
add_subdirectory(server)
# 添加可执行文件



