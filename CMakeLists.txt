# ===========================================================================
#  tmv — 终端音乐影像播放器（规格 v2 / Windows）
#
#  一条命令构建出单个可执行文件（在 Developer PowerShell for VS 里，
#  或者直接用仓库自带的包装脚本，它会帮你加载 vcvars64）：
#
#      .\scripts\build.ps1
#      # 产物：build\tmv.exe
#
#  依赖（构建工具，不在本模板内）：
#    · Visual Studio 2026 / MSVC 19.5x（提供 cl.exe）
#    · Windows SDK 10.0.19041 以上（WASAPI + 控制台 API）
#    · CMake >= 3.20、Ninja
#
#  构建期不联网：解码库随源码放在 third_party/，没有任何 FetchContent/download。
#  第三方音频/终端框架一律不用：WASAPI 与 Win32 控制台 API 是唯一的外部接口。
# ===========================================================================
cmake_minimum_required(VERSION 3.20)
project(tmv VERSION 0.2.0 LANGUAGES C CXX)

# ---------------------------------------------------------------------------
#  平台自检：这是 Windows 专用工程（SPEC §1）
# ---------------------------------------------------------------------------
if(NOT WIN32)
  message(FATAL_ERROR
    "本工程只支持 Windows x64（SPEC §1：Windows 10 21H2+ / Windows 11，控制台子系统）。\n"
    "  模板 v1 的 Linux/ALSA 版本已作废。")
endif()

# ---------------------------------------------------------------------------
#  语言标准与构建类型
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 给编辑器 / clangd 用
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 产物固定落在 build\ 根目录：build\tmv.exe
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "构建类型" FORCE)
endif()

option(TMV_WERROR "把警告当作错误（要求构建零警告）" ON)

# ---------------------------------------------------------------------------
#  源文件
#    src/**/*.cpp   —— 自己的代码（audio / dsp / feature / render / viz /
#                      tui / app），新增 .cpp 不用改这份 CMake
#    src/vendor/*.c —— 第三方单头文件的「唯一实现编译单元」
# ---------------------------------------------------------------------------
file(GLOB_RECURSE TMV_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE TMV_VENDOR_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/*.c")

add_library(tmv_warnings INTERFACE)

# /W4 + /WX：SPEC §2 的「构建零警告」
if(MSVC)
  target_compile_options(tmv_warnings INTERFACE /W4)
  if(TMV_WERROR)
    target_compile_options(tmv_warnings INTERFACE /WX)
  endif()
else()
  target_compile_options(tmv_warnings INTERFACE -Wall -Wextra)
  if(TMV_WERROR)
    target_compile_options(tmv_warnings INTERFACE -Werror)
  endif()
endif()

# add_executable 不带 WIN32 关键字 = **控制台子系统**（SPEC §1：
# 不许创建窗口，不许 GDI/D2D/D3D/OpenGL）。别给它加 WIN32。
add_executable(tmv ${TMV_SOURCES} ${TMV_VENDOR_SOURCES})

target_include_directories(tmv PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/dr_libs"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb")

if(MSVC)
  target_compile_options(tmv PRIVATE
    /utf-8               # 源码里有中文注释与字符串字面量
    /permissive-         # 标准一致性（C++20）
    /Zc:__cplusplus      # __cplusplus 报真值
    /EHsc)               # 异常模型；实时路径本身不抛异常
  set_property(TARGET tmv PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

target_compile_definitions(tmv PRIVATE
  TMV_VERSION="${PROJECT_VERSION}"
  UNICODE
  _UNICODE
  WIN32_LEAN_AND_MEAN
  NOMINMAX
  _CRT_SECURE_NO_WARNINGS)

# WASAPI + COM + 多媒体线程优先级 + 计时器精度
#   ole32   —— CoInitializeEx / CoCreateInstance / MMDeviceEnumerator
#   uuid    —— __uuidof(IMMDeviceEnumerator) 一类的 IID
#   avrt    —— AvSetMmThreadCharacteristicsW（把音频线程提到 Pro Audio）
#   winmm   —— timeBeginPeriod（帧节拍 / 计时器精度）
target_link_libraries(tmv PRIVATE ole32 uuid avrt winmm)

# 第三方文件的告警抑制：
#   MSVC 走 src/vendor/decoders_impl.c 里的 #pragma warning(push, 0)——
#   命令行 /w 会被生成器自带的 /W1|/W3 顶掉，出 cl D9025 命令行警告。
#   其它编译器用 -w。
if(NOT MSVC)
  set_source_files_properties(${TMV_VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
endif()

install(TARGETS tmv RUNTIME DESTINATION bin)

if(TMV_WERROR)
  set(TMV_WERROR_POSTFIX " + /WX")
else()
  set(TMV_WERROR_POSTFIX "（警告不致命）")
endif()

# 多配置生成器（Visual Studio）会把 exe 放进 <build>/<Config>/，单配置（Ninja）直接在 <build>/
if(CMAKE_CONFIGURATION_TYPES)
  set(TMV_OUTPUT_DESC "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/<Config>/tmv.exe")
else()
  set(TMV_OUTPUT_DESC "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/tmv.exe")
endif()

message(STATUS "")
message(STATUS "tmv ${PROJECT_VERSION}  audio backend : WASAPI (shared, event-driven)")
message(STATUS "tmv ${PROJECT_VERSION}  build type    : ${CMAKE_BUILD_TYPE}")
message(STATUS "tmv ${PROJECT_VERSION}  warnings      : /W4${TMV_WERROR_POSTFIX}")
message(STATUS "tmv ${PROJECT_VERSION}  output        : ${TMV_OUTPUT_DESC}")
message(STATUS "")