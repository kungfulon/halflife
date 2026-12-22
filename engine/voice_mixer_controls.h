#ifndef HL_ENGINE_VOICE_MIXER_CONTROLS_H
#define HL_ENGINE_VOICE_MIXER_CONTROLS_H


class IMixerControls
{
protected:
	virtual ~IMixerControls( void ) {}

public:
	typedef enum
	{
		MicBoost,
		MicVolume,
		MicMute,
		NumControls
	} Control;

	virtual void Release( void ) = 0;
	virtual bool GetValue_Float( Control iControl, float &value ) = 0;
	virtual bool SetValue_Float( Control iControl, float value ) = 0;
	virtual bool SelectMicrophoneForWaveInput( void ) = 0;
};

IMixerControls *GetMixerControls( void );

#endif // HL_ENGINE_VOICE_MIXER_CONTROLS_H
