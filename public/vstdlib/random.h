#ifndef VSTDLIB_RANDOM_H
#define VSTDLIB_RANDOM_H
#ifdef _WIN32
#pragma once
#endif

#include "vstdlib.h"
#include <stddef.h>
class IUniformRandomStream
{
public:
	virtual void SetSeed( int ) = 0;
	virtual float RandomFloat( float flLow = 0.0f, float flHigh = 1.0f ) = 0;
	virtual int RandomInt( int, int ) = 0;
};
class VSTDLIB_CLASS CUniformRandomStream : public IUniformRandomStream
{
	int m_idum;
	int m_iy;
	int m_iv[32];

public:
	CUniformRandomStream( void );
	virtual void SetSeed( int );
	virtual float RandomFloat( float flLow = 0.0f, float flHigh = 1.0f );
	virtual int RandomInt( int, int );

private:
	int GenerateRandomNumber( void );
};
class VSTDLIB_CLASS CGaussianRandomStream
{
	IUniformRandomStream *m_pUniformStream;
	bool m_bHaveValue;
	float m_flRandomValue;

public:
	CGaussianRandomStream( IUniformRandomStream *pUniformStream = NULL );
	void AttachToStream( IUniformRandomStream * );
	float RandomFloat( float, float );
};
VSTDLIB_INTERFACE void InstallUniformRandomStream( IUniformRandomStream *pStream );
VSTDLIB_INTERFACE void RandomSeed( int iSeed );
VSTDLIB_INTERFACE float RandomFloat( float flMinVal, float flMaxVal );
VSTDLIB_INTERFACE int RandomInt( int iMinVal, int iMaxVal );
VSTDLIB_INTERFACE float RandomGaussianFloat( float flMean, float flStdDev );

#endif // VSTDLIB_RANDOM_H
