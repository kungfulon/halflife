#include "DirectorCmd.h"
#include <stdio.h>
#include <string.h>

const char *DRC_CMD_NAME[16] =
{
	"NONE", "START", "EVENT", "MODE", "CAMERA", "TIMESCALE", "MESSAGE", "SOUND", "STATUS", "BANNER", "STUFFTEXT", "CHASE", "INEYE", "MAP", "CAMPATH", "WAYPOINTS"
};

DirectorCmd::DirectorCmd()
{
	Clear();
}

DirectorCmd::~DirectorCmd()
{
	Clear();
}

bool DirectorCmd::GetEventData( int & entity1, int & entity2, int & flags )
{
	bool result;

	result = false;
	if ( m_Type == 2 )
	{
		m_Data.Reset();
		entity1 = m_Data.ReadWord();
		entity2 = m_Data.ReadWord();
		flags = m_Data.ReadLong();
		return true;
	}
	return result;
}

bool DirectorCmd::GetModeData( int & mode )
{
	bool result;

	result = false;
	if ( m_Type == 3 )
	{
		m_Data.Reset();
		mode = m_Data.ReadByte();
		return true;
	}
	return result;
}

bool DirectorCmd::GetChaseData( int & entity1, int & entity2, float & distance, int & flags )
{
	bool result;

	result = false;
	if ( m_Type == 11 )
	{
		m_Data.Reset();
		entity1 = m_Data.ReadByte();
		entity2 = m_Data.ReadByte();
		distance = m_Data.ReadFloat();
		flags = m_Data.ReadByte();
		return true;
	}
	return result;
}

bool DirectorCmd::GetInEyeData( int & player )
{
	bool result;

	result = false;
	if ( m_Type == 12 )
	{
		m_Data.Reset();
		player = m_Data.ReadByte();
		return true;
	}
	return result;
}

bool DirectorCmd::GetMapData( int & entity, float & angle, float & distance )
{
	bool result;

	result = false;
	if ( m_Type == 13 )
	{
		m_Data.Reset();
		entity = m_Data.ReadByte();
		angle = m_Data.ReadFloat();
		distance = m_Data.ReadFloat();
		return true;
	}
	return result;
}

bool DirectorCmd::GetCameraData( vec_t * position, vec_t * angles, float & fov, int & entity )
{
	bool result;

	result = false;
	if ( m_Type == 4 )
	{
		m_Data.Reset();
		*position = m_Data.ReadCoord();
		position[1] = m_Data.ReadCoord();
		position[2] = m_Data.ReadCoord();
		*angles = m_Data.ReadCoord();
		angles[1] = m_Data.ReadCoord();
		angles[2] = m_Data.ReadCoord();
		fov = (float)m_Data.ReadByte();
		entity = m_Data.ReadWord();
		return true;
	}
	return result;
}

bool DirectorCmd::GetCamPathData( vec_t * position, vec_t * angles, float & fov, int & flags )
{
	bool result;

	result = false;
	if ( m_Type == 14 )
	{
		m_Data.Reset();
		*position = m_Data.ReadCoord();
		position[1] = m_Data.ReadCoord();
		position[2] = m_Data.ReadCoord();
		*angles = m_Data.ReadCoord();
		angles[1] = m_Data.ReadCoord();
		angles[2] = m_Data.ReadCoord();
		fov = (float)m_Data.ReadByte();
		flags = m_Data.ReadByte();
		return true;
	}
	return result;
}

bool DirectorCmd::GetSoundData( char * name, float & volume )
{
	bool result;
	const char *src;

	result = false;
	if ( m_Type == 7 )
	{
		m_Data.Reset();
		src = m_Data.ReadString();
		strcpy(name, src);
		volume = m_Data.ReadFloat();
		return true;
	}
	return result;
}

float DirectorCmd::GetTime(  )
{
	return m_Time;
}

int DirectorCmd::GetType(  )
{
	return m_Type;
}

char * DirectorCmd::GetName(  )
{
	return (char *)DRC_CMD_NAME[m_Type];
}

bool DirectorCmd::GetTimeScaleData( float & factor )
{
	bool result;

	result = false;
	if ( m_Type == 5 )
	{
		m_Data.Reset();
		factor = m_Data.ReadFloat();
		return true;
	}
	return result;
}

bool DirectorCmd::GetWayPointsData( int & number )
{
	bool result;

	result = false;
	if ( m_Type == 15 )
	{
		m_Data.Reset();
		number = m_Data.ReadByte();
		return true;
	}
	return result;
}

bool DirectorCmd::GetMessageData( int & effect, int & color, vec_t * position, float & fadein, float & fadeout, float & holdtime, float & fxtime, char * text )
{
	bool result;
	const char *src;

	result = false;
	if ( m_Type == 6 )
	{
		m_Data.Reset();
		effect = m_Data.ReadByte();
		color = m_Data.ReadLong();
		*position = m_Data.ReadFloat();
		position[1] = m_Data.ReadFloat();
		fadein = m_Data.ReadFloat();
		fadeout = m_Data.ReadFloat();
		holdtime = m_Data.ReadFloat();
		fxtime = m_Data.ReadFloat();
		src = m_Data.ReadString();
		strcpy(text, src);
		return true;
	}
	return result;
}

bool DirectorCmd::GetStatusData( int & slots, int & spectators, int & proxies )
{
	bool result;

	result = false;
	if ( m_Type == 8 )
	{
		m_Data.Reset();
		slots = m_Data.ReadLong();
		spectators = m_Data.ReadLong();
		proxies = m_Data.ReadWord();
		return true;
	}
	return result;
}

bool DirectorCmd::GetBannerData( char * filename )
{
	bool result;
	const char *src;

	result = false;
	if ( m_Type == 9 )
	{
		m_Data.Reset();
		src = m_Data.ReadString();
		strcpy(filename, src);
		return true;
	}
	return result;
}

bool DirectorCmd::GetStuffTextData( char * commands )
{
	bool result;
	const char *src;

	result = false;
	if ( m_Type == 10 )
	{
		m_Data.Reset();
		src = m_Data.ReadString();
		strcpy(commands, src);
		return true;
	}
	return result;
}

void DirectorCmd::SetEventData( int entity1, int entity2, int flags )
{
	m_Type = 2;
	m_Data.Resize(8u);
	m_Size = 8;
	m_Data.WriteWord(entity1);
	m_Data.WriteWord(entity2);
	m_Data.WriteLong(flags);
}

void DirectorCmd::SetChaseData( int entity1, int entity2, float distance, int flags )
{
	m_Type = 11;
	m_Data.Resize(9u);
	m_Size = 9;
	m_Data.WriteWord(entity1);
	m_Data.WriteWord(entity2);
	m_Data.WriteFloat(distance);
	m_Data.WriteByte(flags);
}

void DirectorCmd::SetInEyeData( int entity )
{
	m_Type = 12;
	m_Data.Resize(2u);
	m_Size = 2;
	m_Data.WriteWord(entity);
}

void DirectorCmd::SetMapData( int entity, float angle, float distance )
{
	m_Type = 13;
	m_Data.Resize(0xAu);
	m_Size = 10;
	m_Data.WriteWord(entity);
	m_Data.WriteFloat(angle);
	m_Data.WriteFloat(distance);
}

void DirectorCmd::SetStartData(  )
{
	m_Type = 1;
	m_Data.Resize(0);
	m_Size = 0;
}

void DirectorCmd::SetModeData( int mode )
{
	m_Type = 3;
	m_Data.Resize(1u);
	m_Size = 1;
	m_Data.WriteByte(mode);
}

void DirectorCmd::SetCameraData( vec_t * position, vec_t * angles, float fov, int entity )
{
	m_Type = 4;
	m_Data.Resize(0xFu);
	m_Size = 15;
	m_Data.WriteCoord(*position);
	m_Data.WriteCoord(position[1]);
	m_Data.WriteCoord(position[2]);
	m_Data.WriteCoord(*angles);
	m_Data.WriteCoord(angles[1]);
	m_Data.WriteCoord(angles[2]);
	m_Data.WriteByte((int)fov);
	m_Data.WriteWord(entity);
}

void DirectorCmd::SetCamPathData( vec_t * position, vec_t * angles, float fov, int flags )
{
	m_Type = 14;
	m_Data.Resize(0xEu);
	m_Size = 14;
	m_Data.WriteCoord(*position);
	m_Data.WriteCoord(position[1]);
	m_Data.WriteCoord(position[2]);
	m_Data.WriteCoord(*angles);
	m_Data.WriteCoord(angles[1]);
	m_Data.WriteCoord(angles[2]);
	m_Data.WriteByte((int)fov);
	m_Data.WriteByte(flags);
}

void DirectorCmd::SetSoundData( char * name, float volume )
{
	size_t v3;
	int v4;

	v3 = strlen(name);
	m_Type = 7;
	v4 = v3 + 5;
	m_Data.Resize(v3 + 5);
	m_Size = v4;
	m_Data.WriteString(name);
	m_Data.WriteFloat(volume);
}

void DirectorCmd::SetTimeScaleData( float factor )
{
	m_Type = 5;
	m_Data.Resize(4u);
	m_Size = 4;
	m_Data.WriteFloat(factor);
}

void DirectorCmd::SetTime( float time )
{
	m_Time = time;
}

void DirectorCmd::SetMessageData( int effect, unsigned int color, vec_t * position, float fadein, float fadeout, float holdtime, float fxtime, char * text )
{
	size_t v9;
	int v10;

	v9 = strlen(text);
	m_Type = 6;
	v10 = v9 + 30;
	m_Data.Resize(v9 + 30);
	m_Size = v10;
	m_Data.WriteByte(effect);
	m_Data.WriteLong(color);
	m_Data.WriteFloat(*position);
	m_Data.WriteFloat(position[1]);
	m_Data.WriteFloat(fadein);
	m_Data.WriteFloat(fadeout);
	m_Data.WriteFloat(holdtime);
	m_Data.WriteFloat(fxtime);
	m_Data.WriteString(text);
}

void DirectorCmd::Copy( DirectorCmd * cmd )
{
	int size;

	m_Type = 0;
	m_Time = 0.0;
	m_Data.Free();
	m_Time = cmd->m_Time;
	m_Type = cmd->m_Type;
	size = cmd->m_Size;
	m_Size = size;
	m_Index = cmd->m_Index;
	m_Data.Resize(size);
	m_Data.WriteBuf(cmd->m_Data.data, m_Size);
}

void DirectorCmd::SetStatusData( int slots, int spectators, int proxies )
{
	m_Type = 8;
	m_Data.Resize(0xAu);
	m_Size = 10;
	m_Data.WriteLong(slots);
	m_Data.WriteLong(spectators);
	m_Data.WriteWord(proxies);
}

void DirectorCmd::SetBannerData( char * filename )
{
	size_t v2;
	int v3;

	v2 = strlen(filename);
	m_Type = 9;
	v3 = v2 + 1;
	m_Data.Resize(v2 + 1);
	m_Size = v3;
	m_Data.WriteString(filename);
}

void DirectorCmd::SetStuffTextData( char * commands )
{
	size_t v2;
	int v3;

	v2 = strlen(commands);
	m_Type = 10;
	v3 = v2 + 1;
	m_Data.Resize(v2 + 1);
	m_Size = v3;
	m_Data.WriteString(commands);
}

void DirectorCmd::SetWayPoints( int number )
{
	m_Type = 15;
	m_Data.Resize(1u);
	m_Size = 1;
	m_Data.WriteByte(number);
}

bool DirectorCmd::ReadFromStream( BitBuffer *stream )
{
	char *string;
	unsigned char *start;
	int length;
	if ( !stream )
		return false;
	Clear();
	m_Type = stream->ReadByte();
	switch ( m_Type )
	{
	case 1:
		Resize( 0 );
		break;
	case 2:
		Resize( 8 );
		m_Data.WriteBuf( stream, 8 );
		break;
	case 11:
		Resize( 7 );
		m_Data.WriteBuf( stream, 7 );
		break;
	case 3:
		Resize( 1 );
		m_Data.WriteBuf( stream, 1 );
		break;
	case 12:
		Resize( 1 );
		m_Data.WriteBuf( stream, 1 );
		break;
	case 13:
		Resize( 10 );
		m_Data.WriteBuf( stream, 15 );
		break;
	case 4:
		Resize( 15 );
		m_Data.WriteBuf( stream, 15 );
		break;
	case 14:
		Resize( 14 );
		m_Data.WriteBuf( stream, 14 );
		break;
	case 7:
		{
			string = stream->ReadString();
			length = strlen( string ) + 1;
			Resize( length + 4 );
			m_Data.WriteBuf( string, length );
			m_Data.WriteFloat( stream->ReadFloat() );
		}
		break;
	case 5:
		Resize( 4 );
		m_Data.WriteBuf( stream, 4 );
		break;
	case 6:
		{
			start = stream->currentByte;
			stream->SkipBytes( 29 );
			string = stream->ReadString();
			length = strlen( string ) + 1;
			Resize( length + 29 );
			m_Data.WriteBuf( start, 29 );
			m_Data.WriteBuf( string, length );
		}
		break;
	case 8:
		Resize( 10 );
		m_Data.WriteBuf( stream, 10 );
		break;
	case 9:
		{
			string = stream->ReadString();
			length = strlen( string ) + 1;
			Resize( length );
			m_Data.WriteBuf( string, length );
		}
		break;
	case 10:
		{
			string = stream->ReadString();
			length = strlen( string ) + 1;
			Resize( length );
			m_Data.WriteBuf( string, length );
		}
		break;
	case 15:
		{
			Resize( 1 );
			length = stream->ReadByte();
			m_Data.WriteByte( length );
			stream->SkipBytes( 14 * length );
		}
		break;
	default:
		return false;
	}
	return true;
}

void DirectorCmd::WriteToStream( BitBuffer *stream )
{
	if ( stream && m_Type >= 1 && m_Type <= 15 && m_Size <= 254 )
	{
		stream->WriteByte( 51 );
		stream->WriteByte( m_Size + 1 );
		stream->WriteByte( m_Type );
		stream->WriteBuf( m_Data.data, m_Size );
	}
}

char *DirectorCmd::ToString()
{
	static char s[1024];
	int i1, i2, i3;
	float f1, f2, f3, f4;
	vec3_t v1, v2;
	if ( m_Type < 1 || m_Type > 15 )
		return NULL;
	char *t1;
	char t2[1024];
	t1 = (char *)DRC_CMD_NAME[m_Type];
	memset( s, 0, sizeof( s ) );
	switch ( m_Type )
	{
	case 1:
		sprintf( s, "%s", t1 );
		break;
	case 2:
		GetEventData( i1, i2, i3 );
		sprintf( s, "%s %i %i %i", t1, i1, i2, i3 );
		break;
	case 3:
		GetModeData( i1 );
		sprintf( s, "%s %i", t1, i1 );
		break;
	case 11:
		GetChaseData( i1, i2, f1, i3 );
		sprintf( s, "%s %i %i %.1f %i", t1, i1, i2, f1, i3 );
		break;
	case 12:
		GetInEyeData( i1 );
		sprintf( s, "%s %i", t1, i1 );
		break;
	case 13:
		GetMapData( i1, f1, f2 );
		sprintf( s, "%s %i %.1f %.1f", t1, i1, f1, f2 );
		break;
	case 4:
		GetCameraData( v1, v2, f1, i1 );
		sprintf( s, "%s (%.1f %.1f %.1f) (%.1f %.1f %.1f) %.1f %i", t1,
			v1[0], v1[1], v1[2], v2[0], v2[1], v2[2], f1, i1 );
		break;
	case 14:
		GetCamPathData( v1, v2, f1, i1 );
		sprintf( s, "%s (%.1f %.1f %.1f) (%.1f %.1f %.1f) %.1f %i", t1,
			v1[0], v1[1], v1[2], v2[0], v2[1], v2[2], f1, i1 );
		break;
	case 5:
		GetTimeScaleData( f1 );
		sprintf( s, "%s %.2f", t1, f1 );
		break;
	case 6:
		GetMessageData( i1, i2, v1, f1, f2, f3, f4, t2 );
		sprintf( s, "%s \"%s\" %i %x (%.2f %.2f) %.1f, %.1f %.1f %.1f", t1,
			t2, i1, i2, v1[0], v1[1], f1, f2, f3, f4 );
		break;
	case 7:
		GetSoundData( t2, f1 );
		sprintf( s, "%s \"%s\" %.2f", t1, t2, f1 );
		break;
	case 8:
		GetStatusData( i1, i2, i3 );
		sprintf( s, "%s %i %i %i", t1, i1, i2, i3 );
		break;
	case 9:
		GetBannerData( t2 );
		sprintf( s, "%s \"%s\"", t1, t2 );
		break;
	case 10:
		GetStuffTextData( t2 );
		sprintf( s, "%s \"%s\"", t1, t2 );
		break;
	case 15:
		GetWayPointsData( i1 );
		sprintf( s, "%s %i", t1, i1 );
		break;
	}
	return s;
}

void DirectorCmd::FromString( char * string )
{

}
void DirectorCmd::Clear(  )
{
	m_Type = 0;
	m_Time = 0.0;
	m_Data.Free();
}

void DirectorCmd::Resize( int size )
{
	m_Data.Resize(size);
	m_Size = size;
}
