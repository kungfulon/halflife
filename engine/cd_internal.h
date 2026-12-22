#ifndef HL_ENGINE_CD_INTERNAL_H
#define HL_ENGINE_CD_INTERNAL_H

#include "cd.h"

class CCDAudio : public ICDAudio
{
	enum { MAX_REMAP = 100 };
	enum { MP3_PAUSE = 1, MP3_RESUME = 0 };
	static const float TRACK_EXTRA_TIME;

	struct _MP3_AUDIO_STATE
	{
		bool inuse;
		bool suspended;
		bool playing;
		char trackname[512];
		int tracknum;
		bool looping;
		float volume;
	};

	float m_flPlayTime;
	double m_dStartTime;
	double m_dPauseTime;
	double m_dFadeOutTime;
	bool m_bIsCDValid;
	bool m_bIsPlaying;
	bool m_bWasPlaying;
	bool m_bInitialized;
	bool m_bEnabled;
	bool m_bIsLooping;
	bool m_bIsPrimed;
	bool m_bIsInMiddleOfPriming;
	float m_flVolume;
	float m_flMP3Volume;
	int m_nPlayTrack;
	char m_szPendingPlayFilename[512];
	int m_nMaxCDTrack;
	bool m_bResumeOnSwitch;
	unsigned int m_uiDeviceID;
	int m_rgRemapCD[MAX_REMAP];
	_MP3_AUDIO_STATE m_MP3;

public:
	CCDAudio( void );
	virtual ~CCDAudio( void );
	virtual int Init( void );
	virtual void Shutdown( void );
	virtual void Play(int, bool);
	virtual void PlayFile(const char *, bool);
	void Stop( void );
	void FadeOut( void );
	virtual void Pause( void );
	virtual void Resume( void );
	virtual void Frame( void );
	virtual void MP3_Resume_Audio( void );
	virtual void MP3_Suspend_Audio( void );
	void CD_f( void );
	void PrimeTrack(char *, int);

private:
	void ResetCDTimes( void );
	void Eject( void );
	void CloseDoor( void );
	void GetAudioDiskInfo( void );
	void SwitchToLauncher( void );
	void SwitchToEngine( void );
	void Reset( void );
	void _Init(int, int);
	void _Stop(int, int);
	void _Pause(int, int);
	void _Eject(int, int);
	void _CloseDoor(int, int);
	void _GetAudioDiskInfo(int, int);
	void _Play(int, int);
	void _PrimeTrack(int, int);
	void _Resume(int, int);
	void _SwitchToLauncher(int, int);
	void _SwitchToEngine(int, int);
	void _CDUpdate(int, int);
	void _CDReset(int, int);
	bool MP3_PlayTrack(int, bool);
	bool MP3_PlayTrack(const char *, bool);
	void MP3_PlayTrackFinalize(int, bool);
	bool MP3_Init( void );
	void MP3_Shutdown( void );
	float MP3_SetVolume(float);
	bool MP3_InitStream(int, bool);
	bool MP3_InitStream(const char *, bool);
	void MP3_StartStream( void );
	void MP3_StopStream( void );
	void MP3_SetPause(bool);
	void MP3_ReleaseDriver( void );
	void MP3_Loop( void );
};


CCDAudio *GetInteralCDAudio( void );

#endif // HL_ENGINE_CD_INTERNAL_H
