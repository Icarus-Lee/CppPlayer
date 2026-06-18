cmake_minimum_required(VERSION 3.15)
project(GeekPlayer LANGUAGES CXX)

# 强制换装 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 源代码拓扑
set(SOURCE_FILES
    main.cpp
    src/core/Demuxer.cpp
    src/core/VideoDecoder.cpp
    src/core/AudioDecoder.cpp
    src/render/VideoRender.cpp
    src/render/AudioOutput.cpp
    src/sync/AVSync.cpp
)

# ==========================================
# 1. 精准引入依赖库（适配 vcpkg 风格）
# ==========================================

# A. 寻找 SDL2（vcpkg 支持标准的 Target）
find_package(SDL2 REQUIRED)

# B. 寻找 FFmpeg
# 既然 vcpkg 会报大小写不匹配的 Warning 并导出大写变量，我们直接迎合它：
find_package(FFmpeg REQUIRED)

# ==========================================
# 2. 物理构建目标
# ==========================================
add_executable(${PROJECT_NAME} ${SOURCE_FILES})

# 🚀 针对 Windows MSVC 编译器的乱码特效药
if(MSVC)
  # /execution-charset:gbk 强制编译器将可执行文件中的字符串输出转换为 GBK 编码
  target_compile_options(${PROJECT_NAME} PRIVATE "/utf-8")
  # target_compile_options(${PROJECT_NAME} PRIVATE "/execution-charset:gbk")
endif()

# 💡 关键修正一：显式告诉编译器去哪里找 FFmpeg 的头文件
# 因为 vcpkg 的 FFmpeg 脚本将头文件路径存放在 ${FFMPEG_INCLUDE_DIRS} 中
target_include_directories(${PROJECT_NAME} PRIVATE
    src/
    ${FFMPEG_INCLUDE_DIRS}
)

# 💡 关键修正二：直接链接 vcpkg 吐出来的绝对路径库列表
# 你的日志里显示 -- Found FFMPEG 后跟着一长串 .lib 路径，
# 现代 CMake 会自动把那一长串路径捕获并存储在 ${FFMPEG_LIBRARIES} 变量中！
target_link_libraries(${PROJECT_NAME} PRIVATE
    SDL2::SDL2
    ${FFMPEG_LIBRARIES} # 🚀 这一行直接暴力焊死所有 FFmpeg 的 .lib 资产
)
