cmake_minimum_required(VERSION 3.10)
project(TouhouClone)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# 使用 FetchContent 模块获取 SFML
include(FetchContent)
FetchContent_Declare(
  sfml
  GIT_REPOSITORY https://github.com/SFML/SFML.git
  GIT_TAG        2.6.2
)
FetchContent_MakeAvailable(sfml)

# 设置包含目录
include_directories(include)

# 获取所有源文件
file(GLOB SOURCES "src/*.cpp")

# 创建可执行文件
add_executable(TouhouClone ${SOURCES} main.cpp)

# 链接 SFML 库
target_link_libraries(TouhouClone sfml-graphics sfml-window sfml-system sfml-audio)

# 复制 assets 文件夹到构建目录 (Windows specific command for example, or generic)
add_custom_command(TARGET TouhouClone POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:TouhouClone>/assets)

# 复制 SFML DLLs (Debug)
if(WIN32)
    add_custom_command(TARGET TouhouClone POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${sfml_BINARY_DIR}/lib/sfml-graphics-d-2.dll
            ${sfml_BINARY_DIR}/lib/sfml-window-d-2.dll
            ${sfml_BINARY_DIR}/lib/sfml-system-d-2.dll
            ${sfml_BINARY_DIR}/lib/sfml-audio-d-2.dll
            ${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll
            $<TARGET_FILE_DIR:TouhouClone>)
endif()
