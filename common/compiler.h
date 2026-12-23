// Keep SDK and VGUI names visible when including Win32 headers.
// Clear the macros on each inclusion in case Windows came first.
#if defined( _WIN32 ) && defined( __cplusplus )
#ifndef NOMINMAX
#define NOMINMAX
#endif
#undef min
#undef max
#undef GetClassName
#undef PostMessage
#endif

#ifndef HLSDK_COMPILER_H
#define HLSDK_COMPILER_H

// Use the CRT stack allocation names for each platform.
#ifdef _WIN32
#define HLSDK_ALLOCA_HEADER <malloc.h>
#define HLSDK_ALLOCA _alloca
#else
#define HLSDK_ALLOCA_HEADER <alloca.h>
#define HLSDK_ALLOCA alloca
#endif

// These hints control instruction layout in the recovered Linux build.
#if defined( __GNUC__ ) || defined( __clang__ )
#define HLSDK_LIKELY( condition ) __builtin_expect( ( condition ), 1 )
#define HLSDK_UNLIKELY( condition ) __builtin_expect( ( condition ), 0 )
#define HLSDK_FLATTEN __attribute__((flatten))
#define HLSDK_FUNCTION_ALIGN( bytes ) __attribute__((aligned(bytes)))
#define HLSDK_USED __attribute__((used))
#else
#define HLSDK_LIKELY( condition ) ( condition )
#define HLSDK_UNLIKELY( condition ) ( condition )
#define HLSDK_FLATTEN
#define HLSDK_FUNCTION_ALIGN( bytes )
#define HLSDK_USED
#endif

// GCC can preserve source order for individual declarations and labels.
#if defined( __GNUC__ ) && !defined( __clang__ )
#define HLSDK_GCC_NO_REORDER 1
#define HLSDK_NO_REORDER __attribute__((no_reorder))
#define HLSDK_NO_CLONE __attribute__((noclone))
#define HLSDK_HOT_LABEL __attribute__((hot))
#define HLSDK_GCC_OPTIMIZE( ... ) __attribute__((optimize(__VA_ARGS__)))
#else
#define HLSDK_GCC_NO_REORDER 0
#define HLSDK_NO_REORDER
#define HLSDK_NO_CLONE
#define HLSDK_HOT_LABEL
#define HLSDK_GCC_OPTIMIZE( ... )
#endif

#if defined( _MSC_VER )
#define HLSDK_NO_INLINE __declspec(noinline)
#define HLSDK_FORCE_INLINE __forceinline
#elif defined( __GNUC__ ) || defined( __clang__ )
#define HLSDK_NO_INLINE __attribute__((noinline))
#define HLSDK_FORCE_INLINE inline __attribute__((always_inline))
#else
#define HLSDK_NO_INLINE
#define HLSDK_FORCE_INLINE inline
#endif

#endif // HLSDK_COMPILER_H
