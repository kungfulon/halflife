#ifndef HL_ENGINE_CL_SPECTATOR_H
#define HL_ENGINE_CL_SPECTATOR_H

#include "render.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct overviewInfo_s overviewInfo_t;

struct overviewInfo_s
{
	vec3_t origin;
	float z_min;
	float z_max;
	float zoom;
	qboolean rotated;
};


extern overviewInfo_t gDevOverview;
extern local_state_t spectatorState;
extern cvar_t dev_overview;

int CL_IsSpectateOnly( void );
int CL_IsDevOverviewMode( void );
void CL_CalculateDevOverviewParameters( void );
void CL_InitSpectator( void );
qboolean CL_AddEntityToPhysList( int entIndex );
void CL_MoveSpectatorCamera( void );
void CL_SetDevOverView( refdef_t *refdef );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CL_SPECTATOR_H
