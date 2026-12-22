#ifndef HL_ENGINE_PMOVE_H
#define HL_ENGINE_PMOVE_H

#include "engine_common.h"
#include "cvardef.h"
#include "model.h"
#include "progs.h"
#include "pm_defs.h"
#include "pmovedbg.h"

#ifdef __cplusplus
extern "C" {
#endif

extern vec_t player_mins[4][3];
extern vec_t player_maxs[4][3];
#if defined( HW_ENGINE ) && !defined( HL_ENGINE_CORE_ONLY )
extern playermove_t g_clmove;
#endif
extern playermove_t *pmove;
extern playermove_t g_svmove;

extern cvar_t pm_showclip;

qboolean PM_AddToTouched( pmtrace_t tr, vec_t *impactvelocity );
void PM_StuckTouch( int hitent, pmtrace_t *ptraceresult );
void PM_Init( playermove_t *ppm );
qboolean PM_RecursiveHullCheck( hull_t *hull, int num, float p1f, float p2f, vec_t *p1, vec_t *p2, pmtrace_t *trace );
hull_t *PM_HullForBox( vec_t *mins, vec_t *maxs );
int PM_HullPointContents( hull_t *hull, int num, vec_t *p );
hull_t *PM_HullForBsp( physent_t *pe, vec_t *offset );
float PM_TraceModel( physent_t *pEnt, vec_t *start, vec_t *end, trace_t *trace );
void PM_GetModelBounds( struct model_s *mod, vec_t *mins, vec_t *maxs );
int PM_GetModelType( struct model_s *mod );
int PM_LinkContents( vec_t *p, int *pIndex );
int PM_PointContents( vec_t *p, int *truecontents );
int PM_WaterEntity( vec_t *p );
int PM_TruePointContents( vec_t *p );
hull_t *PM_HullForStudioModel( model_t *pModel, vec_t *offset, float frame, int sequence, const vec_t *angles, const vec_t *origin, const byte *pcontroller, const byte *pblending, int *pNumHulls );
pmtrace_t PM_PlayerTrace( vec_t *start, vec_t *end, int traceFlags, int ignore_pe );
int PM_TestPlayerPosition( vec_t *pos, pmtrace_t *ptrace );
int PM_TestPlayerPositionEx(vec_t *pos, pmtrace_t *ptrace, int (*pfnIgnore)(physent_t *));
pmtrace_t PM_PlayerTraceEx(vec_t *start, vec_t *end, int traceFlags, int (*pfnIgnore)(physent_t *));
struct pmtrace_s *PM_TraceLine( float *start, float *end, int flags, int usehull, int ignore_pe );
struct pmtrace_s *PM_TraceLineEx(float *start, float *end, int flags, int usehull, int (*pfnIgnore)(physent_t *));

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_PMOVE_H
