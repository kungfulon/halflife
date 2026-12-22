#ifndef HL_ENGINE_VOICE_GAIN_H
#define HL_ENGINE_VOICE_GAIN_H

#include "steam/steamtypes.h"

class CAutoGain
{
public:
	CAutoGain( void );
	void Reset( int blockSize, float maxGain, float avgToMaxVal, float scale );
	void ProcessSamples( short *pSamples, int nSamples );

private:
	enum { AG_FIX_SHIFT = 7 };
	typedef int32 AGFixed;

	int m_BlockSize;
	float m_MaxGain;
	float m_AvgToMaxVal;
	int m_CurBlockOffset;
	int m_CurTotal;
	int m_CurMax;
	float m_Scale;
	float m_CurrentGain;
	float m_NextGain;
	AGFixed m_FixedCurrentGain;
	AGFixed m_GainMultiplier;
};

#endif // HL_ENGINE_VOICE_GAIN_H
