#ifndef TRIANGLE_EFFECT_H
#define TRIANGLE_EFFECT_H

#include "particleman.h"

class TriSphere : public CBaseParticle
{
public:
	virtual void InitializeSphere(Vector, model_s *, float, float);
	virtual void Draw();
};

class TriCylinder : public CBaseParticle
{
public:
	virtual void Draw();
};

class TriDisk : public CBaseParticle
{
public:
	virtual void Draw();
};

class TriCone : public CBaseParticle
{
public:
	virtual void Draw();
};

void CreateSpark( Vector origin, Vector vNormal, const char *szSpriteName );
void CreateParticles( Vector origin, Vector direction, int count, float speed, int iRand, int rendermode,
	float gravity, float scale, float scaleSpeed, float brightness, float fadeSpeed,
	float life, int type, int texture, int flags, Vector angles, Vector avelocity, Vector color );

#endif // TRIANGLE_EFFECT_H
