#ifndef UMSKT_WIN32_MIN_H
#define UMSKT_WIN32_MIN_H

#include "../stdint_short.h"

#define UMSKT_STD_INPUT_HANDLE ((u32)-10)
#define UMSKT_STD_OUTPUT_HANDLE ((u32)-11)
#define UMSKT_STD_ERROR_HANDLE ((u32)-12)
#define UMSKT_INVALID_HANDLE ((void *)(intptr_t)-1)
#define UMSKT_GENERIC_READ 0x80000000u
#define UMSKT_FILE_SHARE_READ 1u
#define UMSKT_OPEN_EXISTING 3u
#define UMSKT_FILE_ATTRIBUTE_NORMAL 0x80u
#define UMSKT_INVALID_FILE_SIZE 0xFFFFFFFFu
#define UMSKT_RT_RCDATA ((const char *)(uintptr_t)10)

extern "C" {
__declspec(dllimport) void *__stdcall GetStdHandle(u32);
__declspec(dllimport) int __stdcall WriteFile(void *, const void *, u32, u32 *, void *);
__declspec(dllimport) int __stdcall ReadFile(void *, void *, u32, u32 *, void *);
__declspec(dllimport) void *__stdcall CreateFileA(const char *, u32, u32, void *, u32, u32, void *);
__declspec(dllimport) int __stdcall CloseHandle(void *);
__declspec(dllimport) u32 __stdcall GetFileSize(void *, u32 *);
__declspec(dllimport) void *__stdcall FindResourceA(void *, const char *, const char *);
__declspec(dllimport) u32 __stdcall SizeofResource(void *, void *);
__declspec(dllimport) void *__stdcall LoadResource(void *, void *);
__declspec(dllimport) void *__stdcall LockResource(void *);
}

#endif
