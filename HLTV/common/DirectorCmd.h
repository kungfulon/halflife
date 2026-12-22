#ifndef DIRECTORCMD_H
#define DIRECTORCMD_H
#ifdef _WIN32
#pragma once
#endif

#include "Bitbuffer.h"
#include "mathlib.h"

extern const char *DRC_CMD_NAME[];

class DirectorCmd
{
public:
	DirectorCmd(  );
	virtual ~DirectorCmd(  );
	void Clear(  );
	void Copy( DirectorCmd * );
	void Resize( int );
	void FromString( char * );
	char * ToString(  );
	void WriteToStream( BitBuffer * );
	bool ReadFromStream( BitBuffer * );
	int GetType(  );
	char * GetName(  );
	float GetTime(  );
	void SetTime( float );
	void SetStartData(  );
	void SetEventData( int, int, int );
	void SetChaseData( int, int, float, int );
	void SetModeData( int );
	void SetInEyeData( int );
	void SetMapData( int, float, float );
	void SetCameraData( vec_t *, vec_t *, float, int );
	void SetCamPathData( vec_t *, vec_t *, float, int );
	void SetTimeScaleData( float );
	void SetMessageData( int, unsigned int, vec_t *, float, float, float, float, char * );
	void SetSoundData( char *, float );
	void SetStatusData( int, int, int );
	void SetBannerData( char * );
	void SetStuffTextData( char * );
	void SetWayPoints( int );
	bool GetEventData( int &, int &, int & );
	bool GetChaseData( int &, int &, float &, int & );
	bool GetInEyeData( int & );
	bool GetMapData( int &, float &, float & );
	bool GetCameraData( vec_t *, vec_t *, float &, int & );
	bool GetCamPathData( vec_t *, vec_t *, float &, int & );
	bool GetTimeScaleData( float & );
	bool GetMessageData( int &, int &, vec_t *, float &, float &, float &, float &, char * );
	bool GetSoundData( char *, float & );
	bool GetModeData( int & );
	bool GetStatusData( int &, int &, int & );
	bool GetBannerData( char * );
	bool GetStuffTextData( char * );
	bool GetWayPointsData( int & );

public:
	float m_Time;
	int m_Type;
	int m_Size;
	BitBuffer m_Data;
	int m_Index;
};

#endif // DIRECTORCMD_H
