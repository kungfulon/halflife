#ifndef E_EFFECTCLASSES_H
#define E_EFFECTCLASSES_H

#include "particleman.h"

// The SDK exposes the tagged pool allocation only on POSIX.
#ifdef POSIX
#define CZ_NEW_PARTICLE( type ) new( std::nothrow ) type
#else
#include <new>

template <class T> T *CreateCustomParticle()
{
	void *storage = T::operator new( sizeof( T ) );
	if ( !storage )
		return NULL;

	return ::new ( storage ) T;
}

#define CZ_NEW_PARTICLE( type ) CreateCustomParticle<type>()
#endif

class CTriGlass : public CBaseParticle
{
public:
	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);

	float m_flActivateTime;
	float m_flActivatePhysicsTime;
	int m_iXpos;
	int m_iYpos;
	int m_iXDecay;
	int m_iYDecay;
	int m_iGlassWidth;
	int m_iGlassHeight;
	int m_iUser1;
	int m_iUser2;
};

class GlassHandle
{
public:
	GlassHandle() { ClearAll(); }
	void ClearAll()
	{
		for ( int i = 0; i < 40; i++ )
			for ( int j = 0; j < 40; j++ )
				particles[j][i] = NULL;
	}

	CTriGlass *particles[40][40];
};

class CSnowFlake : public CBaseParticle
{
public:
	virtual void Touch(Vector, Vector, int);
	virtual void Think(float);

	bool m_bSpiral;
	bool m_bTouched;
	float m_flSpiralTime;
};

class CRainDrop : public CBaseParticle
{
public:
	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);

	bool m_bTouched;
};

class CGrassPiece : public CBaseParticle
{
public:
	virtual void Think(float);
};

class CTriangleDust : public CBaseParticle
{
public:
	virtual void Think(float);

	bool m_bMod;
	float m_flActivateTime;
};

class CPartSmokeGrenade : public CBaseParticle
{
public:
	virtual void Think(float);

	Vector m_vRingOrigin;
	bool m_bInsideSmoke;
	bool m_bSpawnInside;
	bool m_bDampMod;
	bool m_bAffectedByForce;
};

class CPoisonSmoke : public CBaseParticle
{
public:
	virtual void Think(float);

	Vector m_vRingOrigin;
	bool m_bInsideSmoke;
	bool m_bSpawnInside;
	bool m_bDampMod;
	bool m_bAffectedByForce;
};

class CTriangleWallPuff : public CBaseParticle
{
public:
	virtual void Think(float);

	float m_flActivateTime;
};

class CTriangleCustomGib : public CBaseParticle
{
public:
	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);

	float m_flActivateTime;
};

class CHEGrenadeSmoke : public CBaseParticle
{
public:
	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);

	float m_flActivateTime;
	bool m_bInsideSmoke;
};

class CPartWind : public CBaseParticle
{
public:
	virtual void Think(float);
	virtual void Touch(Vector, Vector, int);
};

class CPartBlowTorchPilot : public CBaseParticle
{
public:
	virtual void Think(float);

	float m_flForward;
};

class CPartBlowTorchGlow : public CBaseParticle
{
public:
	virtual void Think(float);
};

extern GlassHandle g_GlassPanes[40];
void SetBlowTorchAttachment( cl_entity_t *pEntity );
void UpdateBlowTorchEffect();
void CreateGasSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable );
void CreatePoisonSmoke( Vector origin, Vector vVelocity, bool bInsideSmoke, bool bSpawnInside, bool bBlowable );
bool UTIL_CheckForWater( Vector startPos, Vector endPos, Vector &waterLevel );

#endif // E_EFFECTCLASSES_H
