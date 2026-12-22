#include "DemoEventsDialog.h"
#include "DemoEditDialog.h"
#include "IEngineWrapper.h"
#include "IObjectContainer.h"
#include "../HLTV/common/IDemoPlayer.h"
#include "../HLTV/common/DirectorCmd.h"
#include "vgui_controls/ListPanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include "hltv.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

CDemoEventsDialog::CDemoEventsDialog( Panel *parent, const char *name,
	IEngineWrapper *engine, IDemoPlayer *demoPlayer ) : Frame( parent, name, true, false )
{
	SetHDProportional( true );
	m_DemoPlayer = demoPlayer;
	m_Engine = engine;
	SetBounds( 0, 0, GetProportionalScaledValue( 464 ), GetProportionalScaledValue( 380 ) );
	SetSizeable( false );
	surface()->CreatePopup( GetVPanel(), false, true, false, true, true );
	SetTitle( "#GameUI_EventList", true );
	m_EventList = new ListPanel( this, "EventList" );
	Button *add = new Button( this, "AddButton", "#GameUI_Add" );
	Button *remove = new Button( this, "RemoveButton", "#GameUI_Remove" );
	Button *modify = new Button( this, "ModifyButton", "#GameUI_Modify" );
	Button *goto_ = new Button( this, "GotoButton", "#GameUI_Goto" );
	LoadControlSettings( "Resource/DemoEventsDialog.res", NULL );
	m_EventList->AddColumnHeader( 0, "time", "#GameUI_Time", GetProportionalScaledValue( 32 ), 0 );
	m_EventList->AddColumnHeader( 1, "type", "#GameUI_Type", GetProportionalScaledValue( 128 ), 0 );
	m_CurrentCmd = NULL;
	m_EditDialog = new CDemoEditDialog( this, "DemoEditDialog", m_Engine, m_DemoPlayer );
	m_EditDialog->Activate();
}

CDemoEventsDialog::~CDemoEventsDialog()
{
}

void CDemoEventsDialog::OnCommand( const char *command )
{
	if ( !m_DemoPlayer || !m_Engine )
	{
		Frame::OnCommand( command );
		return;
	}
	GetCurrentCmd();
	if ( !strcmp( command, "goto" ) )
		OnGoto();
	else if ( !strcmp( command, "remove" ) )
		OnRemove();
	else if ( !strcmp( command, "modify" ) )
		OnModify();
	else if ( !strcmp( command, "add" ) )
		OnAdd();
	Frame::OnCommand( command );
}

void CDemoEventsDialog::GetCurrentCmd()
{
	m_CurrentCmd = NULL;
	int itemID = m_EventList->GetSelectedItem( 0 );
	if ( itemID >= 0 )
	{
		int row = m_EventList->GetItemCurrentRow( itemID );
		int index = row + 1;
		IObjectContainer *cmdList = m_DemoPlayer->GetCommands();
		if ( cmdList )
		{
			DirectorCmd *cmd = (DirectorCmd *)cmdList->GetFirst();
			while ( cmd )
			{
				if ( index == cmd->m_Index )
				{
					m_CurrentCmd = cmd;
					break;
				}
				cmd = (DirectorCmd *)cmdList->GetNext();
			}
		}
	}
}

void CDemoEventsDialog::OnAdd()
{
	DirectorCmd newcmd;
	vec3_t origin, angles;
	m_DemoPlayer->SetPaused( true );
	m_Engine->GetViewOrigin( origin );
	m_Engine->GetViewAngles( angles );
	newcmd.m_Type = DRC_CMD_CAMERA;
	newcmd.Clear();
	newcmd.m_Time = m_DemoPlayer->GetWorldTime();
	newcmd.SetCameraData( origin, angles, 90.0f, 0 );
	newcmd.m_Index = -1;
	m_EditDialog->SetCommand( &newcmd );
	m_EditDialog->Activate();
}

void CDemoEventsDialog::OnGoto()
{
	if ( m_CurrentCmd )
	{
		m_DemoPlayer->SetWorldTime( m_CurrentCmd->m_Time, false );
		m_DemoPlayer->ExecuteDirectorCmd( m_CurrentCmd );
		m_DemoPlayer->SetPaused( true );
	}
}

void CDemoEventsDialog::OnModify()
{
	if ( m_CurrentCmd )
	{
		m_EditDialog->SetCommand( m_CurrentCmd );
		m_EditDialog->Activate();
	}
}

void CDemoEventsDialog::OnRemove()
{
	if ( m_CurrentCmd )
		m_DemoPlayer->RemoveCommand( m_CurrentCmd->m_Index );
}

void CDemoEventsDialog::OnUpdate()
{
	m_EventList->DeleteAllItems();
	IObjectContainer *cmdList = m_DemoPlayer->GetCommands();
	if ( !cmdList )
		return;
	DirectorCmd *cmd = (DirectorCmd *)cmdList->GetFirst();
	while ( cmd )
	{
		char time[32];
		char index[8];
		sprintf( time, "%03u:%02u:%02u", (int)cmd->m_Time / 60,
			(int)cmd->m_Time % 60, (int)( cmd->m_Time * 100.0f ) % 100 );
		sprintf( index, "%i", cmd->m_Index );
		const char *description = cmd->ToString();
		KeyValues *entry = new KeyValues( index, "time", time, "type", description );
		m_EventList->AddItem( entry, 0, false, false );
		cmd = (DirectorCmd *)cmdList->GetNext();
	}
	m_CurrentCmd = m_DemoPlayer->GetLastCommand();
	if ( m_CurrentCmd )
	{
		int itemID = m_EventList->GetItemIDFromRow( m_CurrentCmd->m_Index - 1 );
		m_EventList->SetSingleSelectedItem( itemID );
	}
	else
	{
		int itemID = m_EventList->GetItemIDFromRow( 0 );
		m_EventList->SetSingleSelectedItem( itemID );
	}
}
