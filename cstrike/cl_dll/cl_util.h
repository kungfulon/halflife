#ifndef CSTRIKE_CL_UTIL_H
#define CSTRIKE_CL_UTIL_H

extern "C" vec3_t vec3_origin;
#include "../../cl_dll/cl_util.h"

inline void PlaySoundAtPitch( char *szSound, float vol, int pitch )
{
	gEngfuncs.pfnPlaySoundByNameAtPitch( szSound, vol, pitch );
}

inline void PlaySoundVoice( char *szSound, float vol, int pitch )
{
	gEngfuncs.pfnPlaySoundVoiceByName( szSound, vol, pitch );
}

#endif
