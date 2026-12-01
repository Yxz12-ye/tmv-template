# ===========================================================================
#  tmv — 终端音乐可视化器
#
#  一条命令构建出单个可执行文件：
#
#      cmake --preset release && cmake --build --preset release
#      # 产物：build/tmv
#
#  依赖（构建工具，不在本模板内）：
#    · CMake >= 3.20
#    · 支持 C++20 的编译器（g++ 13 已验证）
#    · ALSA 或 PulseAudio 开发包（sudo apt install libasound2-dev）
#
#  构建期不联网：解码库随源码放在 third_party/，没有任何 FetchContent/download。
# ===========================================================================
cmake_minimum_required(VERSION 3.20)
project(tmv VERSION 0.1.0 LANGUAGES C CXX)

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

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "构建类型" FORCE)
endif()

option(TMV_WERROR "把警告当作错误（要求构建零警告）" ON)

# ---------------------------------------------------------------------------
#  音频后端：auto | alsa | pulse
#    auto  —— 先找 ALSA，再找 PulseAudio，都没有则构建出「无音频」版本并告警
#    alsa  —— 只要 ALSA，找不到直接失败
#    pulse —— 只要 PulseAudio，找不到直接失败
# ---------------------------------------------------------------------------
set(TMV_AUDIO_BACKEND "auto" CACHE STRING "音频后端：auto | alsa | pulse")
set_property(CACHE TMV_AUDIO_BACKEND PROPERTY STRINGS auto alsa pulse)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

set(TMV_ALSA_FOUND OFF)
set(TMV_PULSE_FOUND OFF)

if(TMV_AUDIO_BACKEND STREQUAL "alsa" OR TMV_AUDIO_BACKEND STREQUAL "auto")
  pkg_check_modules(ALSA QUIET IMPORTED_TARGET alsa)
  if(ALSA_FOUND)
    set(TMV_ALSA_FOUND ON)
  elseif(TMV_AUDIO_BACKEND STREQUAL "alsa")
    message(FATAL_ERROR
      "找不到 ALSA 开发包（pkg-config alsa）。\n"
      "  Debian/Ubuntu: sudo apt install libasound2-dev\n"
      "  Fedora:        sudo dnf install alsa-lib-devel")
  endif()
endif()

if(NOT TMV_ALSA_FOUND AND (TMV_AUDIO_BACKEND STREQUAL "pulse" OR TMV_AUDIO_BACKEND STREQUAL "auto"))
  pkg_check_modules(PULSE QUIET IMPORTED_TARGET libpulse)
  if(PULSE_FOUND)
    set(TMV_PULSE_FOUND ON)
  elseif(TMV_AUDIO_BACKEND STREQUAL "pulse")
    message(FATAL_ERROR
      "找不到 PulseAudio 开发包（pkg-config libpulse）。\n"
      "  Debian/Ubuntu: sudo apt install libpulse-dev\n"
      "  Fedora:        sudo dnf install pulseaudio-libs-devel")
  endif()
endif()

# ---------------------------------------------------------------------------
#  源文件
#    src/**/*.cpp   —— 自己的代码（分层：audio / dsp / feature / render /
#                      viz / tui / app），新增 .cpp 不用改这份 CMake
#    src/vendor/*.c —— 第三方单头文件的「唯一实现编译单元」
# ---------------------------------------------------------------------------
file(GLOB_RECURSE TMV_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE TMV_VENDOR_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/*.c")

# 警告：自己的代码零警告；第三方 .c 关掉警告（不替别人的代码改风格）
add_library(tmv_warnings INTERFACE)
target_compile_options(tmv_warnings INTERFACE -Wall -Wextra)
if(TMV_WERROR)
  target_compile_options(tmv_warnings INTERFACE -Werror)
endif()

add_executable(tmv ${TMV_SOURCES} ${TMV_VENDOR_SOURCES})

target_include_directories(tmv PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/dr_libs"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb")

target_compile_definitions(tmv PRIVATE TMV_VERSION="${PROJECT_VERSION}")
target_link_libraries(tmv PRIVATE tmv_warnings Threads::Threads)

# 第三方文件的告警抑制必须排在 -Wall -Wextra -Werror 之后才生效，
# 因此挂在源文件属性上（命令行里位于 target 选项之后）。
set_source_files_properties(${TMV_VENDOR_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")

# ---------------------------------------------------------------------------
#  接后端
# ---------------------------------------------------------------------------
if(TMV_ALSA_FOUND)
  target_link_libraries(tmv PRIVATE PkgConfig::ALSA)
  target_compile_definitions(tmv PRIVATE TMV_BACKEND_ALSA=1)
  set(TMV_BACKEND_USED "ALSA (libasound ${ALSA_VERSION})")
elseif(TMV_PULSE_FOUND)
  target_link_libraries(tmv PRIVATE PkgConfig::PULSE)
  target_compile_definitions(tmv PRIVATE TMV_BACKEND_PULSE=1)
  set(TMV_BACKEND_USED "PulseAudio (libpulse ${PULSE_VERSION})")
else()
  target_compile_definitions(tmv PRIVATE TMV_BACKEND_NONE=1)
  set(TMV_BACKEND_USED "none")
  message(WARNING
    "没有找到 ALSA / PulseAudio 开发包：本次构建不带音频输出（可视化仍可跑）。\n"
    "  修好它： sudo apt install libasound2-dev")
endif()

install(TARGETS tmv RUNTIME DESTINATION bin)

if(TMV_WERROR)
  set(TMV_WERROR_POSTFIX " + -Werror")
else()
  set(TMV_WERROR_POSTFIX "（警告不致命）")
endif()

message(STATUS "")
message(STATUS "tmv ${PROJECT_VERSION}  audio backend : ${TMV_BACKEND_USED}")
message(STATUS "tmv ${PROJECT_VERSION}  build type    : ${CMAKE_BUILD_TYPE}")
message(STATUS "tmv ${PROJECT_VERSION}  warnings      : -Wall -Wextra${TMV_WERROR_POSTFIX}")
message(STATUS "")