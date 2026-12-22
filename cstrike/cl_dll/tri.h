#ifndef TRI_H
#define TRI_H

#include "particleman.h"

void CreateGasSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable );

class CPartSmokeGrenade : public CBaseParticle
{
public:
	bool m_bInsideSmoke;
	bool m_bSpawnInside;
	bool m_bDampMod;
	Vector m_vRingOrigin;
	bool m_bAffectedByForce;
	int bdsg;
	int dsgads;

	virtual void Think(float);
	virtual void Force( void );
	static CPartSmokeGrenade *Create(Vector, Vector, model_s *, float, float, const char *);
};

class CPartGrassPiece : public CBaseParticle
{
public:
	virtual void Think(float);
};

class CPartSnowFlake : public CBaseParticle
{
public:
	bool m_bSpiral;
	bool m_bTouched;
	float m_flSpiralTime;

	virtual void Touch(Vector, Vector, int);
	virtual void Think(float);
};

class CPartRainDrop : public CBaseParticle
{
public:
	bool m_bTouched;

	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);
};

class CPartWind : public CBaseParticle
{
public:
	virtual void Think(float);
};

#endif // TRI_H
