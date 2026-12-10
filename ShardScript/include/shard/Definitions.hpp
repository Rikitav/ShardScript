#pragma once
#include <stdint.h>

#if defined(SHARDSCRIPT_STATIC)
	#define SHARD_API
#else

	// Microsoft
	#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) || defined(__WIN32)
		#ifdef SHARD_API_EXPORT
			#define SHARD_API __declspec(dllexport)
		#else
			#define SHARD_API __declspec(dllimport)
		#endif

		#define SHARD_FORCE_INLINE __forceinline inline
		#define SHARD_NOINLINE __declspec(noinline)

	// GCC / Clang
	#elif defined(__GNUC__)
		#define SHARD_API __attribute__((visibility("default")))
		#define SHARD_FORCE_INLINE __attribute__((always_inline)) inline
		#define SHARD_NOINLINE __attribute__((noinline))

	// do nothing and hope for the best?
	#else
		#define SHARD_API
		#pragma warning Unknown dynamic link import/export semantics.

	#endif
#endif

// Microsoft
#if defined(_MSC_VER) || defined(__MINGW32__) || defined(__MINGW64__) || defined(__WIN32)
	#define SHARD_FORCE_INLINE __forceinline inline
	#define SHARD_NOINLINE __declspec(noinline)

// GCC / Clang
#elif defined(__GNUC__)
	#define SHARD_FORCE_INLINE __attribute__((always_inline)) inline
	#define SHARD_NOINLINE __attribute__((noinline))

// do nothing and hope for the best?
#else
	#define SHARD_FORCE_INLINE
	#define SHARD_NOINLINE

#endif

// Microsoft
#if defined(_MSC_VER)

	using LibraryHandle = void*;

// GCC / Clang
#elif defined(__GNUC__)

	#include <stdlib.h>
	using LibraryHandle = void*;

// Unknown
#else

	using LibraryHandle = void*;
#endif

#if _DEBUG
	//#pragma warning(disable: 4251)
#endif

constexpr const char* SHARDSCRIPT_VERSION = "0.7.0";
constexpr const wchar_t* SHARDSCRIPT_WVERSION = L"0.7.0";

typedef void shard_void_t;
typedef bool shard_bool_t;
typedef uint8_t shard_byte_t;
typedef int64_t shard_int_t;
typedef size_t shard_nint_t;
typedef double shard_float_t;
typedef wchar_t shard_char_t;
typedef const wchar_t* shard_string_t;

#define SHARD_STRINGIFY_IMPL(x) #x
#define SHARD_STRINGIFY(x) SHARD_STRINGIFY_IMPL(x)
