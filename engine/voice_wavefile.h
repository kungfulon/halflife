#ifndef HL_ENGINE_VOICE_WAVEFILE_H
#define HL_ENGINE_VOICE_WAVEFILE_H


bool ReadWaveFile( const char *pFilename, char *&pData, int &nDataBytes, int &wBitsPerSample, int &nChannels, int &nSamplesPerSec );
bool WriteWaveFile( const char *pFilename, const char *pData, int nBytes, int wBitsPerSample, int nChannels, int nSamplesPerSec );

#endif // HL_ENGINE_VOICE_WAVEFILE_H
