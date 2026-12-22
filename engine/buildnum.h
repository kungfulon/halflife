#ifndef HL_ENGINE_BUILDNUM_H
#define HL_ENGINE_BUILDNUM_H

// __DATE__ and __TIME__ of the original i386 builds, including day padding.
#define ENGINE_BUILD_DATE "Oct  8 2024"
#ifdef SW_ENGINE
#define ENGINE_BUILD_TIME "01:35:03"
#elif defined(HW_ENGINE)
#define ENGINE_BUILD_TIME "01:35:13"
#else
#define ENGINE_BUILD_TIME "01:34:04"
#endif

#endif // HL_ENGINE_BUILDNUM_H
