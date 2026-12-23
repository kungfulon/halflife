#include "../common/compiler.h"
#include "ModInfo.h"
#include "EngineInterface.h"
#include "FileSystem.h"
#include "vgui/KeyValues.h"
#include "vgui_controls/Controls.h"
#include HLSDK_ALLOCA_HEADER
#include <string.h>
#include "../common/stricmp.h"

CModInfo &ModInfo()
{
	static CModInfo s_ModInfo;
	return s_ModInfo;
}

CModInfo::CModInfo()
{
	m_pModData = new KeyValues( "ModData" );
}

CModInfo::~CModInfo()
{
}

void CModInfo::FreeModInfo()
{
	if ( m_pModData )
	{
		m_pModData->deleteThis();
		m_pModData = NULL;
	}
}

const char *CModInfo::GetStartMap()
{
	return m_pModData->GetString( "startmap", "c0a0" );
}

const char *CModInfo::GetTrainMap()
{
	return m_pModData->GetString( "trainmap", "t0a0" );
}

bool CModInfo::IsMultiplayerOnly()
{
	return !stricmp( m_pModData->GetString( "type" ), "multiplayer_only" );
}

bool CModInfo::IsSinglePlayerOnly()
{
	return !stricmp( m_pModData->GetString( "type" ), "singleplayer_only" );
}

bool CModInfo::BShowAnimatedTitle()
{
	return !stricmp( m_pModData->GetString( "animated_title", "0" ), "1" );
}

bool CModInfo::BHasHDBackground()
{
	return !stricmp( m_pModData->GetString( "hd_background", "0" ), "1" );
}

bool CModInfo::BShowSimpleLoadingDialog()
{
	return IsSinglePlayerOnly() || !stricmp( m_pModData->GetString( "game", "0" ), "Opposing Force" );
}

bool CModInfo::NoModels()
{
	return !stricmp( m_pModData->GetString( "nomodels", "0" ), "1" );
}

bool CModInfo::NoHiModel()
{
	return !stricmp( m_pModData->GetString( "nohimodel", "0" ), "1" );
}

const char *CModInfo::GetFallbackDir()
{
	return m_pModData->GetString( "fallback_dir" );
}

bool CModInfo::UseFallbackDirMaps()
{
	return !stricmp( m_pModData->GetString( "fallback_maps", "1" ), "1" );
}

bool CModInfo::GetDetailedTexture()
{
	return !stricmp( m_pModData->GetString( "detailed_textures", "0" ), "1" );
}

const char *CModInfo::GetGameDescription()
{
	return m_pModData->GetString( "game", "Half-Life" );
}

const char *CModInfo::GetMPFilter()
{
	return m_pModData->GetString( "mpfilter" );
}

void CModInfo::LoadCurrentGameInfo()
{
	const char *filename = "liblist.gam";
	FileHandle_t fh = vgui2::filesystem()->Open( filename, "rb" );
	if ( fh )
	{
		int len = vgui2::filesystem()->Size( fh );
		if ( len > 0 )
		{
			char *buf = (char *)HLSDK_ALLOCA( len + 1 );
			vgui2::filesystem()->Read( buf, len, fh );
			buf[len] = 0;
			LoadGameInfoFromBuffer( buf, len );
		}
		vgui2::filesystem()->Close( fh );
	}
}

void CModInfo::LoadGameInfoFromBuffer( const char *buffer, int bufferSize )
{
	char token[1024];
	bool done = false;
	char *p = (char *)buffer;
	while ( p && !done )
	{
		char key[256];
		char value[256];
		p = engine->COM_ParseFile( p, token );
		if ( !token[0] )
		{
			break;
		}
		strcpy( key, token );
		p = engine->COM_ParseFile( p, token );
		strcpy( value, token );
		m_pModData->SetString( key, value );
	}
}
