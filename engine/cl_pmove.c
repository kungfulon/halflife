#define HL_ENGINE_CORE_ONLY
#include "engine_common.h"
#include "model.h"
#include "client.h"
#include "common.h"
#include "cmd_internal.h"
#ifdef SW_ENGINE
#include "d_iface.h"
#include "cl_extrap.h"
#else
#include "pm_movevars.h"
#endif
#include "eiface.h"
#include "pmove.h"
#include "cl_pmove.h"

void CL_ClientQueueEvent( int flags, int index, int client_index, float delay, event_args_t *pargs );
void CL_DemoQueueSound( int channel, const char *sample, float volume, float attenuation, int flags, int pitch );

void PM_CL_PlaybackEventFull( int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 )
{
	event_args_t eargs;

	if ( flags & FEV_SERVER )
		return;
	Q_memset( &eargs, 0, sizeof( eargs ) );
	VectorCopy( origin, eargs.origin );
	VectorCopy( angles, eargs.angles );
	eargs.fparam1 = fparam1;
	eargs.fparam2 = fparam2;
	eargs.iparam1 = iparam1;
	eargs.iparam2 = iparam2;
	eargs.bparam1 = bparam1;
	eargs.bparam2 = bparam2;

	CL_ClientQueueEvent( flags, eventindex, clientindex, delay, &eargs );
}

const char *PM_CL_TraceTexture( int ground, float *vstart, float *vend )
{
	physent_t *pe;
	msurface_t *psurf;
	int firstnode = 0;
	vec3_t start, end;

	if ( ground < 0 || ground >= pmove->numphysent )
		return NULL;

	pe = &pmove->physents[ground];
	if ( !pe->model )
		return NULL;

	if ( ground > 0 )
	{
		vec3_t offset;
		hull_t *phull = &pe->model->hulls[0];
		VectorAdd( phull->clip_mins, pe->origin, offset );
		VectorSubtract( vstart, offset, start );
		VectorSubtract( vend, offset, end );
		firstnode = phull->firstclipnode;
		if ( pe->angles[0] || pe->angles[1] || pe->angles[2] )
		{
			vec3_t forward, right, up, temp;
			AngleVectors( pe->angles, forward, right, up );

			VectorCopy( start, temp );
			start[0] = DotProduct( temp, forward );
			start[1] = -DotProduct( temp, right );
			start[2] = DotProduct( temp, up );

			VectorCopy( end, temp );
			end[0] = DotProduct( temp, forward );
			end[1] = -DotProduct( temp, right );
			end[2] = DotProduct( temp, up );
		}
	}
	else
	{
		VectorCopy( vstart, start );
		VectorCopy( vend, end );
	}

	if ( pe->model && pe->model->type == mod_brush && pe->model->nodes )
	{
		psurf = SurfaceAtPoint( pe->model, pe->model->nodes + firstnode, start, end );
		if ( psurf )
			return psurf->texinfo->texture->name;
	}
	return NULL;
}

float g_laststepgap = 0.0f;

void PM_CL_PlaySound( int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch )
{
	sfx_t *sfx;
	sfx_t sfxsentence;
	int i;

	if ( !pmove->runfuncs )
		return;

	{
		static float last;
		g_laststepgap = cl.time - last;
		last = cl.time;
	}
	if ( fFlags & SND_SENTENCE )
	{
		i = Q_atoi( sample + 1 );
		snprintf( sfxsentence.name, sizeof( sfxsentence.name ), "!%s", rgpszrawsentence[i] );
		sfx = &sfxsentence;
	}
	else
	{
		sfx = CL_LookupSound( sample );
	}

	if ( cls.demorecording )
		CL_DemoQueueSound( channel, sample, volume, attenuation, fFlags, pitch );

	if ( channel == CHAN_STATIC )
		S_StartStaticSound( pmove->player_index + 1, channel, sfx, pmove->origin, volume, attenuation, fFlags, pitch );
	else
		S_StartDynamicSound( pmove->player_index + 1, channel, sfx, pmove->origin, volume, attenuation, fFlags, pitch );
}
