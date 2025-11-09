cmake_minimum_required(VERSION 3.20)

project(synClientServer)

# 设置C++版本
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置boost库的路径
set(BOOST_ROOT ${PROJECT_SOURCE_DIR}/third_party_lib/boost_1_88_0)
# 设置jsoncpp路径
set(JsonCpp_ROOT ${PROJECT_SOURCE_DIR}/third_party_lib/jsoncpp)

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)    # 设置可执行文件输出路径
set(RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)  # 设置动态库输出路径
set(ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)  # 设置静态库输出路径

if(NOT EXISTS ${BOOST_ROOT})
	message(FATAL_ERROR "Boost路径不存在: ${BOOST_ROOT}")
else()
	message("***************************Boost 路径已找到***************************")
endif()

# boost
include_directories(${BOOST_ROOT})  # 包含头文件
link_directories(${BOOST_ROOT}/stage/lib)  # 包含链接的库文件

# jsoncpp
include_directories(${JsonCpp_ROOT}/include)  # 包含头文件
link_directories(${JsonCpp_ROOT}/lib)  # 包含链接的库文件

# add_subdirectory(ProjectTest)
# add_subdirectory(sync_client_server)
# add_subdirectory(sync_client_server_communication_proxy)
# add_subdirectory(async_client_server)
# add_subdirectory(async_client_server_improvement)

# add_subdirectory(async_client_server_send_queue)
# add_subdirectory(async_client_server_packet_framing)

add_subdirectory(async_client_server_logic_layer)

# 添加可执行文件



