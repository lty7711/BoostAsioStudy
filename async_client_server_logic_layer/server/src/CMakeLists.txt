cmake_minimum_required(VERSION 3.20)
project(myServerPacketLogicalLayer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SOURCE_FILES *.cpp)

# file(GLOB HEADER_FILES *.h)

add_executable(${PROJECT_NAME} 
    ${SOURCE_FILES}
)

target_link_libraries(${PROJECT_NAME} jsoncpp_static)