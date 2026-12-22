#include <vstdlib/random.h>
#include <tier0/fasttimer.h>
#include <tier0/threadtools.h>
#include <math.h>
#include <tier1/utlbuffer.h>

static CUniformRandomStream s_UniformStream;
static CGaussianRandomStream s_GaussianStream;
static IUniformRandomStream *s_pUniformStream = &s_UniformStream;

void InstallUniformRandomStream( IUniformRandomStream *pStream )
{
	s_pUniformStream = pStream ? pStream : &s_UniformStream;
}

void RandomSeed( int iSeed )
{
	s_pUniformStream->SetSeed( iSeed );
}

float RandomFloat( float flMinVal, float flMaxVal )
{
	return s_pUniformStream->RandomFloat( flMinVal, flMaxVal );
}

int RandomInt( int iMinVal, int iMaxVal )
{
	return s_pUniformStream->RandomInt( iMinVal, iMaxVal );
}

float RandomGaussianFloat( float flMean, float flStdDev )
{
	return s_GaussianStream.RandomFloat( flMean, flStdDev );
}

CUniformRandomStream::CUniformRandomStream()
{
	CCycleCount cycle;
	SetSeed( (int)cycle.GetTimestamp() ^ ThreadGetCurrentProcessId() );
}

void CUniformRandomStream::SetSeed( int iSeed )
{
	m_idum = ( iSeed < 0 ) ? iSeed : -iSeed;
	m_iy = 0;
}

int CUniformRandomStream::GenerateRandomNumber()
{
	int j;
	int k;
	if ( m_idum <= 0 || !m_iy )
	{
		if ( -m_idum < 1 )
			m_idum = 1;
		else
			m_idum = -m_idum;
		for ( j = 39; j >= 0; --j )
		{
			k = m_idum / 127773;
			m_idum = 16807 * ( m_idum - k * 127773 ) - 2836 * k;
			if ( m_idum < 0 )
				m_idum += 2147483647;
			if ( j < 32 )
				m_iv[j] = m_idum;
		}
		m_iy = m_iv[0];
	}
	k = m_idum / 127773;
	m_idum = 16807 * ( m_idum - k * 127773 ) - 2836 * k;
	if ( m_idum < 0 )
		m_idum += 2147483647;
	j = m_iy / 67108864;
	m_iy = m_iv[j];
	m_iv[j] = m_idum;
	return m_iy;
}

float CUniformRandomStream::RandomFloat( float flLow, float flHigh )
{
	float fl = GenerateRandomNumber() * ( 1.f / 2147483647 );
	if ( fl > 0.99999988f )
		fl = 0.99999988f;
	return ( fl * ( flHigh - flLow ) ) + flLow;
}

int CUniformRandomStream::RandomInt( int iLow, int iHigh )
{
	unsigned int maxAcceptable;
	unsigned int x = iHigh - iLow + 1;
	unsigned int n;
	if ( x <= 1 || x > 0x80000000U )
		return iLow;
	maxAcceptable = 0x7fffffff - ( 0x80000000U % x );
	do
	{
		n = GenerateRandomNumber();
	} while ( n > maxAcceptable );
	return iLow + ( n % x );
}

CGaussianRandomStream::CGaussianRandomStream( IUniformRandomStream *pUniformStream )
{
	AttachToStream( pUniformStream );
}

void CGaussianRandomStream::AttachToStream( IUniformRandomStream *pUniformStream )
{
	m_pUniformStream = pUniformStream;
	m_bHaveValue = false;
}

float CGaussianRandomStream::RandomFloat( float flMean, float flStdDev )
{
	IUniformRandomStream *pUniformStream = m_pUniformStream ? m_pUniformStream : s_pUniformStream;
	float fac, rsq, v1, v2;
	if ( !m_bHaveValue )
	{
		do
		{
			v1 = 2.0f * pUniformStream->RandomFloat() - 1.0f;
			v2 = 2.0f * pUniformStream->RandomFloat() - 1.0f;
			rsq = v1 * v1 + v2 * v2;
		} while ( rsq > 1.0f || rsq == 0.f );
		fac = sqrtf( -2.0 * log( rsq ) / rsq );
		m_flRandomValue = v1 * fac;
		m_bHaveValue = true;
		return ( v2 * fac ) * flStdDev + flMean;
	}
	m_bHaveValue = false;
	return m_flRandomValue * flStdDev + flMean;
}
