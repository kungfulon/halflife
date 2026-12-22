#ifndef FOG_H
#define FOG_H

struct FogParameters
{
	float color[3];
	float density;
	bool affectsSkyBox;
};

extern FogParameters g_FogParameters;
extern cvar_t *cl_fog_density;
extern cvar_t *cl_fog_r;
extern cvar_t *cl_fog_g;
extern cvar_t *cl_fog_b;

#endif // FOG_H
