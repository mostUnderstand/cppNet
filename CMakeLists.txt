# 1. 设置最低版本要求
cmake_minimum_required(VERSION 3.10)

if(POLICY CMP0167)
  cmake_policy(SET CMP0167 NEW)
endif()

# 2. 项目名称
project(CppLearning)

# 未指定构建类型时默认 Debug，保证调试器能看到源码和变量
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# 供 clangd / IDE 使用：在 build/ 生成 compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 3. 设置 C++ 标准（建议至少使用 C++17，甚至是 C++20）
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 4. Boost（CONFIG：与 Homebrew Boost 1.90 一致；不再请求已移除的 boost_system 组件）
find_package(Boost CONFIG REQUIRED)
find_package(jsoncpp CONFIG REQUIRED)

# 5. 指定生成的可执行文件名，以及它包含的源文件
add_executable(Server server.cpp session.cpp server_main.cpp MsgNode.cpp LogicSystem.cpp LogicNode.cpp AsioIOServicePool.cpp)
target_link_libraries(Server PRIVATE Boost::headers JsonCpp::JsonCpp)
