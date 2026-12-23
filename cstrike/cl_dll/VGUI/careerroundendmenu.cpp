#include <stdio.h>
#include <stdlib.h>
#include "../../../common/stricmp.h"
#include <wchar.h>
#include "hud.h"
#include "cl_util.h"
#include "careermenus.h"
#include "careerroundendmenu.h"
#include "GameUI_Interfaces.h"
#include "GameUI/ICareerUI.h"
#include "GameUI/IMusicManager.h"
#include "CareerBox.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "shared_util.h"

using namespace vgui2;

void IN_AttackUp();
void IN_ScoreUp();

CareerMatchStatus TheCareerMatchStatus;

void ShowCareerRoundEndMenu( int ctWins, int tWins, int neededWins, int winBy, int roundResult )
{
	TheCareerMatchStatus.ctWins = ctWins;
	TheCareerMatchStatus.tWins = tWins;
	TheCareerMatchStatus.neededWins = neededWins;
	TheCareerMatchStatus.winBy = winBy;
	TheCareerMatchStatus.roundResult = roundResult;

	if ( gViewPortInterface )
	{
		CCareerBaseBox::CloseOpenBoxes( false );
		for ( int i = 1; i < MENU_COUNT; ++i )
		{
			if ( i != MENU_CLASS_T && i != MENU_CLASS_CT && i != MENU_TEAM )
				gViewPortInterface->HideVGUIMenu( i );
		}
		gViewPortInterface->ShowVGUIMenu( MENU_CAREER_ROUND_END );
	}
}

void ShowCareerMatchEndMenu( int ctWins, int tWins, int neededWins, int winBy, int roundResult )
{
	TheCareerMatchStatus.ctWins = ctWins;
	TheCareerMatchStatus.tWins = tWins;
	TheCareerMatchStatus.neededWins = neededWins;
	TheCareerMatchStatus.winBy = winBy;
	TheCareerMatchStatus.roundResult = roundResult;

	if ( gViewPortInterface )
	{
		CCareerBaseBox::CloseOpenBoxes( false );
		gViewPortInterface->HideAllVGUIMenu();
		gViewPortInterface->ShowVGUIMenu( MENU_CAREER_MATCH_END );
	}
}

void OnRoundEndMenuOpen( bool didWin )
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		g_pCareerUI->OnRoundEndMenuOpen( didWin );
	else if ( g_pMusicManager )
	{
		if ( didWin )
			g_pMusicManager->StartTrack( TRACKTYPE_ROUNDWIN, false );
		else
			g_pMusicManager->StartTrack( TRACKTYPE_ROUNDLOSE, false );
	}
}

void OnRoundEndMenuClose( bool stillPlaying )
{
	if ( g_pCareerUI && g_pCareerUI->IsPlayingMatch() )
		g_pCareerUI->OnRoundEndMenuClose( stillPlaying );
	else if ( g_pMusicManager )
		g_pMusicManager->FadeOutTrack();
}

wchar_t *GetTaskStatusString( ICareerTask *task )
{
	const int BufLen = 512;
	static wchar_t partialStr[BufLen];
	char ascii[BufLen];
	wchar_t tmpBuf[BufLen];
	partialStr[0] = 0;

	if ( task->IsComplete() )
	{
		localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_Complete" ), 0 );
	}
	else
	{
		int numLeft = task->GetRepeat() - task->GetPartial();
		if ( numLeft > 0 && task->GetRepeat() > 1 )
		{
			if ( task->IsMaxRoundTime() )
				localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialIncomplete" ), 0 );
			else
			{
				sprintf( ascii, "%d", numLeft );
				localize()->ConvertANSIToUnicode( ascii, tmpBuf, sizeof( tmpBuf ) );
				localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialRemaining" ), 1, tmpBuf );
			}
		}
		else if ( task->MustSurvive() && numLeft <= 0 )
			localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialMustLive" ), 0 );
		else
			localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialIncomplete" ), 0 );
	}
	return partialStr;
}

class TaskLabel : public vgui2::Label
{
protected:
	Color m_flashColor;
	Color m_completeColor;
	Color m_incompleteColor;
	float m_interval;
	float m_lastTransition;
	int m_transitionsLeft;
	bool m_isComplete;
	bool m_isFlashColor;

public:
	TaskLabel(vgui2::Panel *, const char *, const char *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnThink( void );
	void SetTaskStatus(bool);
};

TaskLabel::TaskLabel( Panel *parent, const char *panelName, const char *text )
	: Label( parent, panelName, text )
{
	m_isComplete = false;
	m_isFlashColor = false;
	m_transitionsLeft = 0;
}

void TaskLabel::ApplySchemeSettings( IScheme *pScheme )
{
	m_completeColor = pScheme->GetColor( "TaskComplete", Color( 0, 0, 255, 255 ) );
	m_incompleteColor = pScheme->GetColor( "TaskIncomplete", Color( 255, 0, 0, 255 ) );
	m_flashColor = pScheme->GetColor( "TaskFlash", Color( 255, 255, 255, 0 ) );
	m_interval = atof( pScheme->GetResourceString( "TaskFlashPeriod" ) );
	SetFont( pScheme->GetFont( "Task", IsProportional() ) );
	if ( m_transitionsLeft < 0 )
		m_transitionsLeft = atoi( pScheme->GetResourceString( "TaskNumFlashes" ) );
	if ( m_isComplete )
		SetFgColor( m_completeColor );
}

void TaskLabel::OnThink()
{
	if ( m_isComplete )
		return;
	float now = gEngfuncs.GetAbsoluteTime();
	if ( now >= m_lastTransition + m_interval && m_transitionsLeft > 0 )
	{
		m_lastTransition = now;
		if ( m_isFlashColor )
			SetFgColor( m_flashColor );
		else
			SetFgColor( m_incompleteColor );
		m_isFlashColor = !m_isFlashColor;
		--m_transitionsLeft;
	}
	else if ( m_transitionsLeft <= 0 )
	{
		SetFgColor( m_flashColor );
		m_isFlashColor = true;
	}
}

void TaskLabel::SetTaskStatus( bool complete )
{
	m_isComplete = complete;
	m_isFlashColor = false;
	m_lastTransition = gEngfuncs.GetAbsoluteTime();
	m_transitionsLeft = -1;
	if ( complete )
		SetFgColor( m_completeColor );
	else
		SetFgColor( m_incompleteColor );
}

void PopulateTaskLabels( TaskLabelVector &taskLabel, TaskLabelVector &statusLabel, Label *pSummary, bool showTasksRemaining )
{
	int numTaskLabels = taskLabel.Count();
	int i;
	for ( i = 0; i < taskLabel.Count(); ++i )
	{
		taskLabel[i]->SetText( "" );
		statusLabel[i]->SetText( "" );
	}
	for ( i = 0; i < statusLabel.Count(); ++i )
	{
		taskLabel[i]->SetText( "" );
		statusLabel[i]->SetText( "" );
	}
	if ( pSummary )
		pSummary->SetText( "" );
	if ( !g_pCareerUI )
		return;
	if ( numTaskLabels != statusLabel.Count() )
		return;

	int tasksRemaining = 0;
	wchar_t tmpBuf[128];
	wchar_t ibuf[1024];
	ibuf[0] = 0;

	ITaskVec *tv = g_pCareerUI->GetCurrentTaskVec();
	int taskNum = 0;
	for ( ITaskVecIt it = tv->begin(); it != tv->end(); ++it )
	{
		ICareerTask *task = *it;
		const wchar_t *unicodeTaskName = task->GetLocalizedTaskName();
		if ( !unicodeTaskName )
			continue;
		if ( !task->IsComplete() )
			++tasksRemaining;
		taskLabel[taskNum]->SetTaskStatus( task->IsComplete() );
		taskLabel[taskNum]->SetText( unicodeTaskName );
		statusLabel[taskNum]->SetTaskStatus( task->IsComplete() );
		statusLabel[taskNum]->SetText( GetTaskStatusString( task ) );
		++taskNum;
	}
	if ( !pSummary )
		return;
	if ( tasksRemaining && showTasksRemaining )
	{
		const char *lookup = tasksRemaining != 1 ? "#Career_TaskStatusUnfinished" : "#Career_TaskStatusUnfinishedSingle";
		char ascii[64];
		snprintf( ascii, sizeof( ascii ), "%d", tasksRemaining );
		localize()->ConvertANSIToUnicode( ascii, tmpBuf, sizeof( tmpBuf ) );
		localize()->ConstructString( ibuf, sizeof( ibuf ), localize()->Find( lookup ), 1, tmpBuf );
		pSummary->SetText( ibuf );
	}
	else if ( !tasksRemaining )
		pSummary->SetText( localize()->Find( "#Career_TaskStatusDone" ) );
}

void PopulateWinsAndLosses( bool playAsCT, Label *pWinsLabel, Label *pLossesLabel )
{
	wchar_t string1[1024];
	wchar_t wInt[2][6];
	if ( playAsCT )
	{
		swprintf( wInt[0], 6, L"%d", TheCareerMatchStatus.ctWins );
		localize()->ConstructString( string1, 1024, localize()->Find( "#Career_RoundWinsCT" ), 1, wInt[0] );
		pWinsLabel->SetText( string1 );
		swprintf( wInt[0], 6, L"%d", TheCareerMatchStatus.tWins );
		localize()->ConstructString( string1, 1024, localize()->Find( "#Career_RoundWinsT" ), 1, wInt[0] );
		pLossesLabel->SetText( string1 );
	}
	else
	{
		swprintf( wInt[0], 6, L"%d", TheCareerMatchStatus.ctWins );
		localize()->ConstructString( string1, 1024, localize()->Find( "#Career_RoundWinsCT" ), 1, wInt[0] );
		pLossesLabel->SetText( string1 );
		swprintf( wInt[0], 6, L"%d", TheCareerMatchStatus.tWins );
		localize()->ConstructString( string1, 1024, localize()->Find( "#Career_RoundWinsT" ), 1, wInt[0] );
		pWinsLabel->SetText( string1 );
	}
}

CCSCareerRoundEndMenu::CCSCareerRoundEndMenu( Panel *parent )
	: CCSCareerBaseMenu( parent, "CSCareerRoundEnd", false )
{
	SetTitle( "#Career_Round_End_Menu", true );
	m_pWinsLabel = new Label( this, "Wins", "" );
	m_pLossesLabel = new Label( this, "Losses", "" );
	m_pNeededLabel = new Label( this, "Needed", "" );
	m_pRoundResultLabel = new Label( this, "RoundResult", "" );
	m_pImminentVictoryLabel = new Label( this, "ImminentVictory", "" );
	m_pTaskNoticeLabel = new Label( this, "TaskNotice", "" );
	m_pContinueButton = new Button( this, "ok", "" );
	m_pSurrenderButton = new Button( this, "surrender", "" );

	LoadControlSettings( "Resource/UI/CSCareerRoundEnd.res", NULL );
	for ( int i = 0; ; ++i )
	{
		TaskLabel *taskLabel = NULL;
		TaskLabel *statusLabel = NULL;
		taskLabel = dynamic_cast<TaskLabel *>( FindChildByName( SharedVarArgs( "Task%d", i ), true ) );
		statusLabel = dynamic_cast<TaskLabel *>( FindChildByName( SharedVarArgs( "TaskStatus%d", i ), true ) );
		if ( !taskLabel || !statusLabel )
			break;
		m_pTaskLabels.AddToTail( taskLabel );
		m_pTaskStatusLabels.AddToTail( statusLabel );
	}
}

Panel *CCSCareerRoundEndMenu::CreateControlByName( const char *controlName )
{
	if ( !stricmp( "TaskLabel", controlName ) )
	{
		TaskLabel *pLabel = new TaskLabel( this, NULL, "" );
		return pLabel;
	}
	return CCSCareerBaseMenu::CreateControlByName( controlName );
}

CCSCareerRoundEndMenu::~CCSCareerRoundEndMenu()
{
}

void CCSCareerRoundEndMenu::Update()
{
	IN_AttackUp();
	IN_ScoreUp();
	gEngfuncs.pfnClientCmd( "-score; -attack; -attack2; -voicerecord\n" );
	if ( !g_pCareerUI || !g_pCareerUI->IsPlayingMatch() )
		m_pSurrenderButton->SetVisible( false );
	else
		m_pSurrenderButton->SetVisible( true );

	bool isCT = true;
	if ( g_pCareerUI && !g_pCareerUI->PlayAsCT() )
		isCT = false;
	PopulateWinsAndLosses( isCT, m_pWinsLabel, m_pLossesLabel );
	wchar_t string1[1024];
	wchar_t wInt[2][6];
	swprintf( wInt[0], 6, L"%d", TheCareerMatchStatus.neededWins );
	swprintf( wInt[1], 6, L"%d", TheCareerMatchStatus.winBy );
	localize()->ConstructString( string1, 2048, localize()->Find( "#Career_MatchTasks" ), 2, wInt[0], wInt[1] );
	m_pNeededLabel->SetText( string1 );

	switch ( TheCareerMatchStatus.roundResult )
	{
	case 1:
		if ( isCT )
		{
			m_pRoundResultLabel->SetText( "#Career_RoundWin" );
			OnRoundEndMenuOpen( true );
		}
		else
		{
			m_pRoundResultLabel->SetText( "#Career_RoundLose" );
			OnRoundEndMenuOpen( false );
		}
		break;
	case 2:
		if ( isCT )
		{
			m_pRoundResultLabel->SetText( "#Career_RoundLose" );
			OnRoundEndMenuOpen( false );
		}
		else
		{
			m_pRoundResultLabel->SetText( "#Career_RoundWin" );
			OnRoundEndMenuOpen( true );
		}
		break;
	default:
		m_pRoundResultLabel->SetText( "#Career_RoundDraw" );

		break;
	}
	PopulateTaskLabels( m_pTaskLabels, m_pTaskStatusLabels, m_pTaskNoticeLabel, true );
	int wins = isCT ? TheCareerMatchStatus.ctWins : TheCareerMatchStatus.tWins;
	int losses = isCT ? TheCareerMatchStatus.tWins : TheCareerMatchStatus.ctWins;
	if ( wins + 1 >= TheCareerMatchStatus.neededWins && wins - losses >= TheCareerMatchStatus.winBy - 1 )
		m_pImminentVictoryLabel->SetText( "#Career_ImminentVictory" );
	else if ( losses + 1 >= TheCareerMatchStatus.neededWins && losses - wins >= TheCareerMatchStatus.winBy - 1 )
		m_pImminentVictoryLabel->SetText( "#Career_ImminentDefeat" );
	else
		m_pImminentVictoryLabel->SetText( L"" );
	m_pContinueButton->RequestFocus( 0 );
	gEngfuncs.pfnClientCmd( "setpause\n" );
	gViewPortInterface->CloseTutorTextWindow();
}

void CCSCareerRoundEndMenu::OnCommand( const char *command )
{
	if ( !stricmp( command, "disconnect" ) )
	{
		CCareerQueryBox *pBox = new CCareerQueryBox( "#Career_Surrender", "#GameUI_QuitConfirmationText", "CareerBoxSurrender", this );
		pBox->AddActionSignalTarget( this );
		pBox->DoModal();
		return;
	}
	if ( !stricmp( command, "surrender" ) )
		command = "disconnect";
	gEngfuncs.pfnClientCmd( "unpause\n" );
	if ( stricmp( command, "vguicancel" ) )
		gEngfuncs.pfnClientCmd( (char *)command );
	else
		gViewPortInterface->HideBackGround();
	OnClose();
	CCSCareerBaseMenu::OnCommand( command );
	OnRoundEndMenuClose( stricmp( command, "disconnect" ) != 0 );
}
