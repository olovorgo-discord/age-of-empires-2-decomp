#ifndef AOE2_PC_MEMORY_WIN32_ABI_H
#define AOE2_PC_MEMORY_WIN32_ABI_H

#if defined(_MSC_VER)
#define PC_WINAPI __stdcall
#elif defined(__GNUC__) && defined(__i386__)
#define PC_WINAPI __attribute__((stdcall))
#else
#define PC_WINAPI
#endif

#endif // AOE2_PC_MEMORY_WIN32_ABI_H
