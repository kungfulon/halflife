#ifndef HL_ENGINE_WINQUAKE_H
#define HL_ENGINE_WINQUAKE_H

#ifdef __cplusplus
extern "C" {
#endif

// Window users include port.h for the native handle type.
#ifdef PORT_H
extern HWND *pmainwindow;
#endif

extern int giActive;
extern int giStateInfo;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_WINQUAKE_H
