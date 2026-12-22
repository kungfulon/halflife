#include <stdio.h>
#include "voice_gain.h"
#include <algorithm>

CAutoGain::CAutoGain( void )
{
	Reset( 128, 5.0f, 0.5f, 1.0f );
}

void CAutoGain::Reset( int blockSize, float maxGain, float avgToMaxVal, float scale )
{
	m_BlockSize = blockSize;
	m_MaxGain = maxGain;
	m_AvgToMaxVal = avgToMaxVal;
	m_CurBlockOffset = 0;
	m_CurTotal = 0;
	m_CurMax = 0;
	m_CurrentGain = 1.0f;
	m_NextGain = 1.0f;
	m_Scale = scale;
	m_GainMultiplier = 0;
	m_FixedCurrentGain = 1 << AG_FIX_SHIFT;
}

void CAutoGain::ProcessSamples( short *pSamples, int nSamples )
{
	short *pCurPos = pSamples;
	int nSamplesLeft = nSamples;
	while ( nSamplesLeft )
	{
		int nToProcess = std::min( nSamplesLeft, m_BlockSize - m_CurBlockOffset );
		for ( int iSample = 0; iSample < nToProcess; ++iSample )
		{
			if ( pCurPos[iSample] < 0 )
			{
				m_CurTotal -= pCurPos[iSample];
				if ( -pCurPos[iSample] > m_CurMax )
					m_CurMax = -pCurPos[iSample];
			}
			else
			{
				m_CurTotal += pCurPos[iSample];
				if ( pCurPos[iSample] > m_CurMax )
					m_CurMax = pCurPos[iSample];
			}

			AGFixed gain = m_FixedCurrentGain + iSample * m_GainMultiplier;
			int newval = (pCurPos[iSample] * gain) >> AG_FIX_SHIFT;
			pCurPos[iSample] = std::min( 32767, std::max( newval, -32768 ) );
		}
		pCurPos += nToProcess;
		nSamplesLeft -= nToProcess;

		// The original leaves the offset unchanged, even for a partial block.
		if ( m_CurBlockOffset % m_BlockSize == 0 )
		{
			m_CurrentGain = m_NextGain;
			m_FixedCurrentGain = (AGFixed)(m_CurrentGain * (double)(1 << AG_FIX_SHIFT));
			int avg = m_CurTotal / m_BlockSize;
			float modifiedMax = avg + (m_CurMax - avg) * m_AvgToMaxVal;
			m_NextGain = std::min( 32767.0f / modifiedMax, m_MaxGain ) * m_Scale;
			float fGainMultiplier = (m_NextGain - m_CurrentGain) / (m_BlockSize - 1);
			m_GainMultiplier = (AGFixed)(fGainMultiplier * (double)(1 << AG_FIX_SHIFT));
			m_CurTotal = 0;
			m_CurMax = 0;
		}
	}
}
