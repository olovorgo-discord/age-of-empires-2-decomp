#ifndef RECONSTRUCTION_COMPAT_H
#define RECONSTRUCTION_COMPAT_H

#include <cstdint>
#include <csignal>
#include <cstring>
#include <string>

#if defined(_MSC_VER) && !defined(__clang__) && !defined(AOE2_DISABLE_MSVC_COMPAT)
#include <intrin.h>
#ifndef __attribute__
#define __attribute__(...)
#endif
#define __builtin_memcpy memcpy
#define __builtin_memset memset
#define __I_break(code) __debugbreak()
#ifndef SIGTRAP
#define SIGTRAP 5
#endif
#endif

#endif
