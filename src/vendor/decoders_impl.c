/*
 * 第三方单头文件解码库的唯一实现编译单元。
 *
 * 它们在 third_party/ 里是「头文件形态」，实现代码必须恰好在一个 TU 里展开，
 * 所以这个文件只做一件事：把四个 IMPLEMENTATION 宏打开。
 *
 * 这里属于模板的构建脚手架，不要往里加业务代码；
 * 也不要重复打开这些宏（会出现重复符号）。
 *
 *   dr_wav   v0.14.7  （Public Domain / MIT-0）
 *   dr_mp3   v0.7.5   （Public Domain / MIT-0）
 *   dr_flac  v0.13.5  （Public Domain / MIT-0）
 *   stb_vorbis v1.25  （Public Domain / MIT）
 */

#if defined(_MSC_VER)
/* 第三方代码的警告不参与本项目的「零警告」要求。
   用 #pragma warning(push, 0) 而不是命令行 /w：/w 会和生成器自带的
   /W1|/W3 打架（cl D9025 命令行警告），MSVC 生成器下就破功了。 */
#pragma warning(push, 0)
#endif

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#define DR_FLAC_IMPLEMENTATION
#include "dr_flac.h"

#include "stb_vorbis.c"

#if defined(_MSC_VER)
#pragma warning(pop)
#endif