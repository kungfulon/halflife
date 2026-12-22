#include "quakedef.h"
#include "sv_pmove.h"

void EV_SV_Playback( int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles,
	float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 );

void PM_SV_PlaybackEventFull( int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles,
	float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2 )
{
	EV_SV_Playback( flags | FEV_NOTHOST, clientindex, eventindex, delay, origin, angles,
		fparam1, fparam2, iparam1, iparam2, bparam1, bparam2 );
}

void PM_SV_PlaySound( int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch )
{
	SV_StartSound( SND_NOTHOST, host_client->edict, channel, sample, (int)( volume * 255 ), attenuation, fFlags, pitch );
}

const char *PM_SV_TraceTexture( int ground, vec_t *vstart, vec_t *vend )
{
	physent_t *pe;
	edict_t *pent;
	if ( ground < 0 || ground >= pmove->numphysent )
		return NULL;

	pe = &pmove->physents[ground];
	if ( !pe->model || pe->info < 0 || pe->info >= sv.max_edicts )
		return NULL;

	pent = &sv.edicts[pe->info];
	if ( !pent )
		return NULL;
	return TraceTexture( pent, vstart, vend );
}
