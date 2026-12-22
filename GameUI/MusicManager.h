#ifndef MUSICMANAGER_H
#define MUSICMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "GameUI/IMusicManager.h"

class MusicManager : public IMusicManager
{
public:
	MusicManager();
	virtual ~MusicManager();
	virtual void StartTrack( TrackType track, bool looping );
	virtual void StopTrack();
	virtual void FadeOutTrack();
	virtual bool IsPlayingTrack();
	virtual bool IsPlayingTrack( TrackType track );
	void Init();
	void Reset();

protected:
	TrackType m_currentTrack;
	struct TrackInfo
	{
		char t_path[4096];
		bool looping;
	};
	TrackInfo m_tracks[TRACKTYPE_NUM];
	bool m_useLoopingInfo;
};

extern MusicManager *TheMusicManager;
void CreateMusicManager();
void ShutdownMusicManager();

#endif // MUSICMANAGER_H
