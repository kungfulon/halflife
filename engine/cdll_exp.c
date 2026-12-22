#define HL_SOFTWARE_MODEL

#include "quakedef.h"
#include "vid.h"
#include "vgui2/text_draw.h"

extern int g_bIsCStrike;
extern int g_bIsCZero;
void Cbuf_AddFilteredText( char *text );
int Cmd_ForwardToServerUnreliable( void );
pfnUserMsgHook HookServerMsg( const char *pszName, pfnUserMsgHook pfn );
void Cmd_AddHUDCommand( char *cmd_name, xcommand_t function );
sfx_t *S_PrecacheSound( char *name );
void S_StartDynamicSound( int entnum, int entchannel, sfx_t *sfx, vec_t *origin, float fvol, float attenuation, int flags, int pitch );
struct sfx_s *CL_LookupSound( const char *pName );
extern vec3_t r_origin;
void SCR_CenterPrint( char *str );
int Draw_StringLen( const char *psz, unsigned int font );
qboolean ValidStuffText( const char *cmd );

int vid_stretched;

int hudGetScreenInfo( SCREENINFO *pscrinfo )
{
	RecEnghudGetScreenInfo( pscrinfo );
	if ( !pscrinfo || pscrinfo->iSize != sizeof( SCREENINFO ) )
		return 0;

	pscrinfo->iWidth = vid.width;
	pscrinfo->iHeight = vid.height;
#ifdef SW_ENGINE
	pscrinfo->iFlags = 0;
	if ( vid_stretched )
		pscrinfo->iFlags |= SCRINFO_STRETCHED;
#else
	pscrinfo->iFlags = SCRINFO_SCREENFLASH;
#endif
	pscrinfo->iCharHeight = VGUI2_MessageFontInfo( pscrinfo->charWidths, VGUI2_GetCreditsFont() );
	return sizeof( SCREENINFO );
}

struct cvar_s *hudRegisterVariable( char *szName, char *szValue, int flags )
{
	RecEnghudRegisterVariable( szName, szValue, flags );
	cvar_t *cv = Z_Malloc( sizeof( cvar_t ) );
	cv->name = szName;
	cv->string = szValue;
	cv->flags = flags | FCVAR_CLIENTDLL;
	Cvar_RegisterVariable( cv );
	return cv;
}

float hudGetCvarFloat( char *szName )
{
	if ( !szName )
		return 0;
	RecEnghudGetCvarFloat( szName );
	cvar_t *cv = Cvar_FindVar( szName );
	return cv ? cv->value : 0;
}

char *hudGetCvarString( char *szName )
{
	if ( !szName )
		return NULL;
	RecEnghudGetCvarString( szName );
	cvar_t *cv = Cvar_FindVar( szName );
	return cv ? cv->string : NULL;
}

int hudAddCommand( char *cmd_name, void (*function)( void ) )
{
	RecEnghudAddCommand( cmd_name, function );
	Cmd_AddHUDCommand( cmd_name, function );
	return 1;
}

int hudServerCmd( char *pszCmdString )
{
	char buf[2048];
	RecEnghudServerCmd( pszCmdString );
	snprintf( buf, sizeof( buf ), "cmd %s", pszCmdString );
	Cmd_TokenizeString( buf );
	Cmd_ForwardToServer();
	return 0;
}

int hudServerCmdUnreliable( char *pszCmdString )
{
	char buf[2048];
	RecEnghudServerCmdUnreliable( pszCmdString );
	snprintf( buf, sizeof( buf ), "cmd %s", pszCmdString );
	Cmd_TokenizeString( buf );
	return Cmd_ForwardToServerUnreliable();
}

int hudClientCmd( char *pszCmdString )
{
	RecEnghudClientCmd( pszCmdString );
	if ( !pszCmdString )
		return 0;
	Cbuf_AddText( pszCmdString );
	Cbuf_AddText( "\n" );
	return 1;
}

int hudFilteredClientCmd( char *pszCmdString )
{
	RecEnghudFilteredClientCmd( pszCmdString );
	if ( !pszCmdString || !ValidStuffText( pszCmdString ) )
		return 0;
	Cbuf_AddFilteredText( pszCmdString );
	Cbuf_AddFilteredText( "\n" );
	return 1;
}

int hudHookUserMsg( char *szMsgName, pfnUserMsgHook pfn )
{
	RecEnghudHookUserMsg( szMsgName, pfn );
	return HookServerMsg( szMsgName, pfn ) != NULL;
}

void hudGetPlayerInfo( int ent_num, hud_player_info_t *pinfo )
{
	RecEnghudGetPlayerInfo( ent_num, pinfo );
	if ( ent_num > cl.maxclients || ent_num <= 0 ||
		!cl.players[ent_num - 1].name || !cl.players[ent_num - 1].name[0] )
	{
		pinfo->name = NULL;
		pinfo->thisplayer = false;
		return;
	}
	ent_num--;
	pinfo->name = cl.players[ent_num].name;
	pinfo->ping = cl.players[ent_num].ping;
	pinfo->spectator = cl.players[ent_num].spectator;
	pinfo->packetloss = cl.players[ent_num].packet_loss;
	pinfo->thisplayer = cl.playernum == ent_num;
	pinfo->topcolor = cl.players[ent_num].topcolor;
	pinfo->bottomcolor = cl.players[ent_num].bottomcolor;
	pinfo->model = cl.players[ent_num].model;
	if ( g_bIsCStrike || g_bIsCZero )
		pinfo->m_nSteamID = cl.players[ent_num].m_nSteamID;
}

void hudPlaySoundByName( char *szSound, float volume )
{
	RecEnghudPlaySoundByName( szSound, volume );

	volume = volume > 0.0f ? (volume < 1.0f ? volume : 1.0f) : 0.0f;

	sfx_t *sfx = S_PrecacheSound( szSound );
	if ( sfx )
		S_StartDynamicSound( cl.viewentity, CHAN_ITEM, sfx, r_origin, volume, 1.0, 0, PITCH_NORM );
	else
		Con_DPrintf( "invalid sound %s\n", szSound );
}

void hudPlaySoundByNameAtPitch( char *szSound, float volume, int pitch )
{
	RecEnghudPlaySoundByName( szSound, volume );

	volume = volume > 0.0f ? (volume < 1.0f ? volume : 1.0f) : 0.0f;
	if ( pitch < 0 )
		pitch = 0;

	sfx_t *sfx = S_PrecacheSound( szSound );
	if ( sfx )
		S_StartDynamicSound( cl.viewentity, CHAN_ITEM, sfx, r_origin, volume, 1.0, 0, pitch );
	else
		Con_DPrintf( "invalid sound %s\n", szSound );
}

void hudPlaySoundVoiceByName( char *szSound, float volume, int pitch )
{
	RecEnghudPlaySoundVoiceByName( szSound, volume );

	volume = volume > 0.0f ? (volume < 1.0f ? volume : 1.0f) : 0.0f;
	if ( pitch < 0 )
		pitch = 0;

	sfx_t *sfx = S_PrecacheSound( szSound );
	if ( sfx )
		S_StartDynamicSound( cl.viewentity, CHAN_BOT, sfx, r_origin, volume, 1.0, 0, pitch );
	else
		Con_DPrintf( "invalid sound %s\n", szSound );
}

void hudPlaySoundByIndex( int iSound, float volume )
{
	RecEnghudPlaySoundByIndex( iSound, volume );

	volume = volume > 0.0f ? (volume < 1.0f ? volume : 1.0f) : 0.0f;
	if ( iSound < 0 || iSound >= MAX_SOUNDS )
	{
		Con_DPrintf( "invalid sound %i\n", iSound );
		return;
	}
	S_StartDynamicSound( cl.viewentity, CHAN_ITEM, cl.sound_precache[iSound], r_origin, volume, 1.0, 0, PITCH_NORM );
}

void hudPlaySoundByNameAtLocation( char *szSound, float volume, float *origin )
{
	RecEnghudPlaySoundByNameAtLocation( szSound, volume, origin );

	volume = volume > 0.0f ? (volume < 1.0f ? volume : 1.0f) : 0.0f;

	struct sfx_s *sfx = CL_LookupSound( szSound );
	if ( sfx )
		S_StartDynamicSound( cl.viewentity, CHAN_AUTO, sfx, origin, volume, 1.0, 0, PITCH_NORM );
}

void hudDrawConsoleStringLen( const char *string, int *width, int *height )
{
	RecEnghudDrawConsoleStringLen( string, width, height );
	*width = Draw_StringLen( string, VGUI2_GetConsoleFont() );
	*height = VGUI2_GetFontTall( VGUI2_GetConsoleFont() );
}

void hudConsolePrint( const char *string )
{
	RecEnghudConsolePrint( string );
	Con_Printf( "%s", string );
}

void hudCenterPrint( const char *string )
{
	RecEnghudConsolePrint( string );
	SCR_CenterPrint( (char *)string );
}

void hudGetClientOrigin( vec_t *origin )
{
	cl_entity_t *ent = &cl_entities[cl.viewentity];
	if ( ent->index - 1 == cl.playernum )
	{
		VectorCopy( cl.simorg, origin );
	}
	else
	{
		VectorCopy( ent->origin, origin );
	}
}
