#include "ivoicerecord.h"
#include <AL/al.h>
#include <AL/alc.h>
#include <stddef.h>

class VoiceRecord_OpenAL : public IVoiceRecord
{
	ALCdevice *m_Device;
	int m_nSampleRate;

protected:
	virtual ~VoiceRecord_OpenAL( void );

public:
	VoiceRecord_OpenAL( void );
	virtual void Release( void );
	virtual bool RecordStart( void );
	virtual void RecordStop( void );
	virtual bool Init(int);
	virtual void Idle( void );
	virtual int GetRecordedData(short *, int);

private:
	bool InitalizeInterfaces( void );
	void ReleaseInterfaces( void );
	void ClearInterfaces( void );
};


VoiceRecord_OpenAL::VoiceRecord_OpenAL( void )
	: m_Device( NULL ), m_nSampleRate( 0 )
{
}

VoiceRecord_OpenAL::~VoiceRecord_OpenAL( void )
{
	ReleaseInterfaces();
}

void VoiceRecord_OpenAL::Release( void )
{
	delete this;
}

bool VoiceRecord_OpenAL::RecordStart( void )
{
	if ( !m_Device )
		InitalizeInterfaces();
	if ( !m_Device )
		return false;
	alcCaptureStart( m_Device );
	return alGetError() == AL_NO_ERROR;
}

void VoiceRecord_OpenAL::RecordStop( void )
{
	if ( m_Device )
		alcCaptureStop( m_Device );
	ReleaseInterfaces();
}

bool VoiceRecord_OpenAL::InitalizeInterfaces( void )
{
	m_Device = alcCaptureOpenDevice( NULL, m_nSampleRate, AL_FORMAT_MONO16, m_nSampleRate * 20 );
	return m_Device && alGetError() == AL_NO_ERROR;
}

bool VoiceRecord_OpenAL::Init( int sampleRate )
{
	m_nSampleRate = sampleRate;
	ReleaseInterfaces();
	return true;
}

void VoiceRecord_OpenAL::ReleaseInterfaces( void )
{
	alcCaptureCloseDevice( m_Device );
	ClearInterfaces();
}

void VoiceRecord_OpenAL::ClearInterfaces( void )
{
	m_Device = NULL;
}

void VoiceRecord_OpenAL::Idle( void )
{
}

int VoiceRecord_OpenAL::GetRecordedData( short *pOut, int nSamples )
{
	int frameCount = 0;
	alcGetIntegerv( m_Device, ALC_CAPTURE_SAMPLES, 1, &frameCount );
	if ( frameCount <= 0 )
		return 0;
	frameCount = nSamples < frameCount ? nSamples : frameCount;
	alcCaptureSamples( m_Device, pOut, frameCount );
	if ( alGetError() != AL_NO_ERROR )
		return 0;
	return frameCount;
}

IVoiceRecord *CreateVoiceRecord( int sampleRate )
{
	VoiceRecord_OpenAL *pRecord = new VoiceRecord_OpenAL;
	if ( pRecord && !pRecord->Init( sampleRate ) )
	{
		pRecord->Release();
		return NULL;
	}
	return pRecord;
}
