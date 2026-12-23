#ifndef HL_ENGINE_CLIENT_API_H
#define HL_ENGINE_CLIENT_API_H

#include "engine_common.h"
#include "cvardef.h"
#include "netadr.h"
#include "progs.h"
#include "cl_entity.h"
#include "kbutton.h"
#include "vmodes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*pfnUserMsgHook)(const char *, int, void *);
struct client_s;
struct engine_studio_api_s;
struct netchan_s;
struct playermove_s;
struct pmtrace_s;
struct r_studio_interface_s;
struct cl_enginefuncs_s;
struct con_nprint_s;
struct screenfade_s;
struct tagPOINT;
#include "cdll_int.h"
#ifdef _WIN32
#include "../common/compiler.h"
#endif

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CLIENT_API_H
