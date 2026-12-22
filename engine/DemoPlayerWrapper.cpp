#include "quakedef.h"
#include "SystemWrapper.h"
#include "DemoPlayerWrapper.h"
#include "HLTV/common/IDemoPlayer.h"

extern "C" void VGuiWrap2_ShowDemoPlayer( void );

static IDemoPlayer *s_DemoPlayer;
static int s_DemoPlayerMode;

int DemoPlayer_Init( void )
{
	s_DemoPlayer = (IDemoPlayer *)gSystemWrapper.GetModule( "demoplayer001", "demoplayer", NULL );
	s_DemoPlayerMode = 0;
	if ( !s_DemoPlayer )
	{
		Con_DPrintf( "Failed to load demo player module.\n" );
		return 0;
	}
	s_DemoPlayer->SetEditMode( COM_CheckParm( "-demoedit" ) != 0 );
	return 1;
}

void DemoPlayer_SetActive( int state )
{
	s_DemoPlayerMode = state;
}

int DemoPlayer_IsActive( void )
{
	return s_DemoPlayer && s_DemoPlayerMode;
}

int DemoPlayer_LoadGame( char *filename )
{
	if ( s_DemoPlayer )
		return s_DemoPlayer->LoadGame( filename );
	return 0;
}

void DemoPlayer_SetEditMode( int state )
{
	if ( s_DemoPlayer )
		s_DemoPlayer->SetEditMode( state != 0 );
}

int DemoPlayer_ReadDemoMessage( unsigned char *buffer, int size )
{
	if ( s_DemoPlayer )
		return s_DemoPlayer->ReadDemoMessage( buffer, size );
	return 0;
}

void DemoPlayer_GetDemoViewInfo( ref_params_t *rp, float *view, int *viewmodel )
{
	if ( s_DemoPlayer )
		s_DemoPlayer->GetDemoViewInfo( rp, view, viewmodel );
}

void DemoPlayer_Stop( void )
{
	if ( s_DemoPlayer )
		s_DemoPlayer->Stop();
}

void DemoPlayer_ShowGUI( void )
{
	if ( s_DemoPlayer )
		VGuiWrap2_ShowDemoPlayer();
}

void DemoPlayer_ReadNetchanState( int *incoming_sequence, int *incoming_acknowledged, int *incoming_reliable_acknowledged, int *incoming_reliable_sequence, int *outgoing_sequence, int *reliable_sequence, int *last_reliable_sequence )
{
	if ( s_DemoPlayer )
		s_DemoPlayer->ReadNetchanState( incoming_sequence, incoming_acknowledged, incoming_reliable_acknowledged,
			incoming_reliable_sequence, outgoing_sequence, reliable_sequence, last_reliable_sequence );
}
