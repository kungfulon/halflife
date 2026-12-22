#include "voice_mixer_controls.h"

class CMixerControls : public IMixerControls
{
public:
	CMixerControls( void ) {}
	virtual void Release( void ) {}
	virtual bool GetValue_Float( Control iControl, float &value ) { return false; }
	virtual bool SetValue_Float( Control iControl, float value ) { return false; }
	virtual bool SelectMicrophoneForWaveInput( void ) { return false; }
	virtual const char *GetMixerName( void ) { return "Linux"; }
	void deleteThis( void );

protected:
	virtual ~CMixerControls( void ) {}
};

IMixerControls *GetMixerControls( void )
{
	return new CMixerControls;
}
