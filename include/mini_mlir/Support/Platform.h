//===- Platform.h - Platform Detection Macros -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines platform detection macros and platform-specific utilities.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_PLATFORM_H
#define MINI_MLIR_SUPPORT_PLATFORM_H

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

//===----------------------------------------------------------------------===//
// Compiler Detection
//===----------------------------------------------------------------------===//

#if defined(__clang__)
  #define MINI_MLIR_COMPILER_CLANG 1
  #define MINI_MLIR_COMPILER_VERSION (__clang_major__ * 10000 + \
                                       __clang_minor__ * 100 + \
                                       __clang_patchlevel__)
#elif defined(__GNUC__)
  #define MINI_MLIR_COMPILER_GCC 1
  #define MINI_MLIR_COMPILER_VERSION (__GNUC__ * 10000 + \
                                       __GNUC_MINOR__ * 100 + \
                                       __GNUC_PATCHLEVEL__)
#elif defined(_MSC_VER)
  #define MINI_MLIR_COMPILER_MSVC 1
  #define MINI_MLIR_COMPILER_VERSION _MSC_VER
#else
  #define MINI_MLIR_COMPILER_UNKNOWN 1
  #define MINI_MLIR_COMPILER_VERSION 0
#endif

//===----------------------------------------------------------------------===//
// Platform Detection
//===----------------------------------------------------------------------===//

#if defined(_WIN32) || defined(_WIN64)
  #define MINI_MLIR_PLATFORM_WINDOWS 1
#elif defined(__APPLE__) && defined(__MACH__)
  #define MINI_MLIR_PLATFORM_MACOS 1
  #define MINI_MLIR_PLATFORM_DARWIN 1
#elif defined(__linux__)
  #define MINI_MLIR_PLATFORM_LINUX 1
#elif defined(__unix__)
  #define MINI_MLIR_PLATFORM_UNIX 1
#else
  #define MINI_MLIR_PLATFORM_UNKNOWN 1
#endif

//===----------------------------------------------------------------------===//
// Architecture Detection
//===----------------------------------------------------------------------===//

#if defined(_M_X64) || defined(__x86_64__) || defined(__amd64__)
  #define MINI_MLIR_ARCH_X86_64 1
#elif defined(_M_IX86) || defined(__i386__)
  #define MINI_MLIR_ARCH_X86 1
#elif defined(_M_ARM64) || defined(__aarch64__)
  #define MINI_MLIR_ARCH_ARM64 1
#elif defined(_M_ARM) || defined(__arm__)
  #define MINI_MLIR_ARCH_ARM 1
#else
  #define MINI_MLIR_ARCH_UNKNOWN 1
#endif

//===----------------------------------------------------------------------===//
// Endianness Detection
//===----------------------------------------------------------------------===//

#if defined(__BYTE_ORDER__)
  #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    #define MINI_MLIR_LITTLE_ENDIAN 1
  #elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    #define MINI_MLIR_BIG_ENDIAN 1
  #endif
#elif defined(_WIN32)
  #define MINI_MLIR_LITTLE_ENDIAN 1
#else
  // Assume little endian for unknown platforms
  #define MINI_MLIR_LITTLE_ENDIAN 1
#endif

//===----------------------------------------------------------------------===//
// Visibility Macros
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #ifdef MINI_MLIR_EXPORTS
    #define MINI_MLIR_API __declspec(dllexport)
  #else
    #define MINI_MLIR_API __declspec(dllimport)
  #endif
#else
  #if MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
    #ifdef MINI_MLIR_EXPORTS
      #define MINI_MLIR_API __attribute__((visibility("default")))
    #else
      #define MINI_MLIR_API
    #endif
  #else
    #define MINI_MLIR_API
  #endif
#endif

// For inline template functions that need explicit instantiation
#define MINI_MLIR_EXTERN_TEMPLATE extern template

//===----------------------------------------------------------------------===//
// Deprecation Macros
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #define MINI_MLIR_DEPRECATED(MSG) __declspec(deprecated(MSG))
#elif MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_DEPRECATED(MSG) __attribute__((deprecated(MSG)))
#else
  #define MINI_MLIR_DEPRECATED(MSG)
#endif

//===----------------------------------------------------------------------===//
// Unreachable Macro
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #define MINI_MLIR_UNREACHABLE(MSG) __assume(0)
#elif MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_UNREACHABLE(MSG) __builtin_unreachable()
#else
  #define MINI_MLIR_UNREACHABLE(MSG) ((void)0)
#endif

//===----------------------------------------------------------------------===//
// Assert Macros
//===----------------------------------------------------------------------===//

#include <cassert>

// Assertion that is always enabled
#define MINI_MLIR_ALWAYS_ASSERT(cond, msg)         \
  do {                                             \
    if (!(cond)) {                                 \
      ::mini_mlir::detail::assertFailed(           \
          __FILE__, __LINE__, __func__, #cond, msg); \
    }                                              \
  } while (false)

// Debug-only assertion
#ifndef NDEBUG
  #define MINI_MLIR_ASSERT(cond, msg) MINI_MLIR_ALWAYS_ASSERT(cond, msg)
#else
  #define MINI_MLIR_ASSERT(cond, msg) ((void)0)
#endif

namespace mini_mlir::detail {

[[noreturn]] inline void assertFailed(const char* file, int line,
                                       const char* func, const char* cond,
                                       const char* msg) {
  fprintf(stderr, "%s:%d: %s: Assertion `%s` failed: %s\n",
          file, line, func, cond, msg ? msg : "");
  std::abort();
}

} // namespace mini_mlir::detail

//===----------------------------------------------------------------------===//
// Likely/Unlikely Hints
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_LIKELY(x)   __builtin_expect(!!(x), 1)
  #define MINI_MLIR_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
  #define MINI_MLIR_LIKELY(x)   (x)
  #define MINI_MLIR_UNLIKELY(x) (x)
#endif

//===----------------------------------------------------------------------===//
// Prefetch Hints
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_PREFETCH(addr, rw, locality) \
    __builtin_prefetch(addr, rw, locality)
#else
  #define MINI_MLIR_PREFETCH(addr, rw, locality) ((void)0)
#endif

//===----------------------------------------------------------------------===//
// Thread Local Storage
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #define MINI_MLIR_THREAD_LOCAL __declspec(thread)
#else
  #define MINI_MLIR_THREAD_LOCAL thread_local
#endif

//===----------------------------------------------------------------------===//
// No-Return Attribute
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #define MINI_MLIR_NO_RETURN __declspec(noreturn)
#elif MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_NO_RETURN __attribute__((noreturn))
#else
  #define MINI_MLIR_NO_RETURN
#endif

//===----------------------------------------------------------------------===//
// Pure and Const Attributes
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_PURE   __attribute__((pure))
  #define MINI_MLIR_CONST  __attribute__((const))
#else
  #define MINI_MLIR_PURE
  #define MINI_MLIR_CONST
#endif

//===----------------------------------------------------------------------===//
// Force Inline
//===----------------------------------------------------------------------===//

#if MINI_MLIR_COMPILER_MSVC
  #define MINI_MLIR_FORCE_INLINE __forceinline
#elif MINI_MLIR_COMPILER_GCC || MINI_MLIR_COMPILER_CLANG
  #define MINI_MLIR_FORCE_INLINE __attribute__((always_inline)) inline
#else
  #define MINI_MLIR_FORCE_INLINE inline
#endif

//===----------------------------------------------------------------------===//
// Unused Variable/Parameter
//===----------------------------------------------------------------------===//

template <typename... Ts>
constexpr void miniMlirUnused(Ts&&...) {}

#define MINI_MLIR_UNUSED(...) ::mini_mlir::miniMlirUnused(__VA_ARGS__)

#endif // MINI_MLIR_SUPPORT_PLATFORM_H
