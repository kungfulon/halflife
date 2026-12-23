#include "game_controls/vgui_avatarimage.h"
#include "hud.h"
#include "cl_util.h"
#include "cl_entity.h"
#include "r_studioint.h"
#include "cstrikeclientscoreboard.h"
#include "game_controls/iviewport.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/ImageList.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <wchar.h>
#include <wctype.h>
#include "shared_util.h"
#include "GameUI/ICareerUI.h"
#include "../../../common/stricmp.h"
#include "../../../common/compiler.h"
using namespace vgui2;

extern engine_studio_api_t IEngineStudio;
extern ICareerUI *g_pCareerUI;

static VGuiLibraryPlayer_t SB_GetPlayerInfo( int index )
{
	return gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( index );
}

static int SB_GetMaxPlayers()
{
	return gViewPortInterface->GetClientDllInterface()->GetMaxPlayers();
}

CCSClientScoreBoardDialog::CCSClientScoreBoardDialog( Panel *parent ) : CClientScoreBoardDialog( parent )
{
	m_iNumTeams = 2;
	m_pShowHealth = NULL;
	m_pShowMoney = NULL;
	m_pShortHeaders = NULL;
	m_pShowAvatars = NULL;

	m_pTopLeftPanel = new CBitmapImagePanel( this, "TopLeftPanel", "gfx/vgui/round_corner_nw" );
	m_pTopRightPanel = new CBitmapImagePanel( this, "TopRightPanel", "gfx/vgui/round_corner_ne" );
	m_pBottomLeftPanel = new CBitmapImagePanel( this, "BottomLeftPanel", "gfx/vgui/round_corner_sw" );
	m_pBottomRightPanel = new CBitmapImagePanel( this, "BottomRightPanel", "gfx/vgui/round_corner_se" );
	m_pTopLeftBorderPanel = new CBitmapImagePanel( this, "TopLeftBorderPanel", "gfx/vgui/round_corner_small_nw" );
	m_pTopRightBorderPanel = new CBitmapImagePanel( this, "TopRightBorderPanel", "gfx/vgui/round_corner_small_ne" );
	m_pBottomLeftBorderPanel = new CBitmapImagePanel( this, "BottomLeftBorderPanel", "gfx/vgui/round_corner_small_sw" );
	m_pBottomRightBorderPanel = new CBitmapImagePanel( this, "BottomRightBorderPanel", "gfx/vgui/round_corner_small_se" );

	m_pImageList = NULL;
	memset( m_iImageAvatars, 0, sizeof( m_iImageAvatars ) );
	m_pTaskLabel = new Label( this, "TaskLabel", "" );
	m_pTaskLabel->SetVisible( false );
	m_pIGA = NULL;
}

CCSClientScoreBoardDialog::~CCSClientScoreBoardDialog()
{
	if ( m_pImageList )
	{
		delete m_pImageList;
		m_pImageList = NULL;
	}
}

void CCSClientScoreBoardDialog::Update( const char *servername, bool teamplay, bool spectator )
{
	int cornerSize = 10;
	if ( IEngineStudio.IsHardware() != 1 )
	{
		cornerSize = 0;
		CClientScoreBoardDialog::Update( servername, teamplay, spectator );
	}
	else
	{
		char adjustedServerName[33];
		snprintf( adjustedServerName, sizeof( adjustedServerName ), " %s", servername );
		CClientScoreBoardDialog::Update( adjustedServerName, teamplay, spectator );
	}

	bool showCorners = IEngineStudio.IsHardware && IEngineStudio.IsHardware();
	m_pTopLeftPanel->SetVisible( showCorners );
	m_pTopRightPanel->SetVisible( showCorners );
	m_pBottomLeftPanel->SetVisible( showCorners );
	m_pBottomRightPanel->SetVisible( showCorners );

	int w = GetWide();
	int h = GetTall();
	const int offset = 1;
	m_pTopLeftPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightPanel->SetBounds( w - cornerSize - offset, 0, cornerSize, cornerSize );
	m_pBottomLeftPanel->SetBounds( 0, h - cornerSize - offset, cornerSize, cornerSize );
	m_pBottomRightPanel->SetBounds( w - cornerSize - offset, h - cornerSize - offset, cornerSize, cornerSize );
	m_pTopLeftBorderPanel->SetBounds( 0, 0, cornerSize, cornerSize );
	m_pTopRightBorderPanel->SetBounds( w - cornerSize - offset, 0, cornerSize, cornerSize );
	m_pBottomLeftBorderPanel->SetBounds( 0, h - cornerSize - offset, cornerSize, cornerSize );
	m_pBottomRightBorderPanel->SetBounds( w - cornerSize - offset, h - cornerSize - offset, cornerSize, cornerSize );

	m_pTopLeftBorderPanel->MoveToFront();
	m_pTopRightBorderPanel->MoveToFront();
	m_pBottomLeftBorderPanel->MoveToFront();
	m_pBottomRightBorderPanel->MoveToFront();
	if ( m_pIGA )
		m_pIGA->SetVisible( false );
}

void CCSClientScoreBoardDialog::PaintBackground()
{
	int x1, x2, y1, y2;
	surface()->DrawSetColor( m_careerBgColor );
	if ( IEngineStudio.IsHardware() != 1 )
	{
		m_pTopLeftPanel->GetPos( x1, y1 );
		m_pBottomRightPanel->GetPos( x2, y2 );
		x2 += m_pBottomRightPanel->GetWide();
		y2 += m_pBottomRightPanel->GetTall();
		surface()->DrawFilledRect( x1, y1, x2, y2 );
		surface()->DrawSetColor( m_borderColor );
		surface()->DrawOutlinedRect( x1, y1, x2, y2 );
		return;
	}

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomLeftPanel->GetPos( x2, y2 );
	y1 += m_pTopLeftPanel->GetTall();
	x2 += m_pBottomLeftPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	x1 += m_pTopLeftPanel->GetWide();
	y2 += m_pBottomRightPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x2 += m_pBottomRightPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2, y2 );

	surface()->DrawSetColor( m_borderColor );
	surface()->DrawSetTextColor( m_borderColor );
	int offset = 0;
	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pBottomLeftPanel->GetPos( x2, y2 );
	y1 += m_pTopLeftPanel->GetTall();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pTopLeftPanel->GetPos( x1, y1 );
	m_pTopRightPanel->GetPos( x2, y2 );
	x1 += m_pTopLeftPanel->GetWide();
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pBottomLeftPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	x1 += m_pBottomLeftPanel->GetWide();
	y1 += m_pBottomLeftPanel->GetTall() - offset;
	y2 += m_pBottomRightPanel->GetTall() - offset;
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );

	m_pTopRightPanel->GetPos( x1, y1 );
	m_pBottomRightPanel->GetPos( x2, y2 );
	y1 += m_pTopRightPanel->GetTall();
	x1 += m_pTopRightPanel->GetWide() - offset;
	x2 += m_pBottomRightPanel->GetWide() - offset;
	surface()->DrawFilledRect( x1, y1, x2 + 1, y2 + 1 );
}

void CCSClientScoreBoardDialog::ApplySchemeSettings( IScheme *pScheme )
{
	CClientScoreBoardDialog::ApplySchemeSettings( pScheme );
	m_careerBgColor = GetSchemeColor( "BuddyListBgColor", GetBgColor(), pScheme );
	m_borderColor = pScheme->GetColor( "BorderBright", Color() );
	m_pPlayerList->SetBgColor( Color() );
	m_pPlayerList->SetBorder( NULL );

	int r, g, b, a;
	m_careerBgColor.GetColor( r, g, b, a );
	Color imageColor( 255, 255, 255, a );
	m_pTopLeftPanel->setImageColor( imageColor );
	m_pTopRightPanel->setImageColor( imageColor );
	m_pBottomLeftPanel->setImageColor( imageColor );
	m_pBottomRightPanel->setImageColor( imageColor );
	m_pTopLeftBorderPanel->setImageColor( m_borderColor );
	m_pTopRightBorderPanel->setImageColor( m_borderColor );
	m_pBottomLeftBorderPanel->setImageColor( m_borderColor );
	m_pBottomRightBorderPanel->setImageColor( m_borderColor );
	if ( m_pImageList )
		delete m_pImageList;
	m_pImageList = new ImageList( false );
	memset( m_iImageAvatars, 0, sizeof( m_iImageAvatars ) );
	m_pPlayerList->SetImageList( m_pImageList, false );
}

void CCSClientScoreBoardDialog::InitScoreboardSections()
{
	for ( int i = 1; i < MAX_PLAYERS; ++i )
	{
		g_PlayerExtraInfo[i].sb_health = -1;
		g_PlayerExtraInfo[i].sb_account = -1;
	}

	m_iPlayersToShow = 0;
	if ( !m_pShowHealth )
	{
		m_pShowHealth = gEngfuncs.pfnGetCvarPointer( "scoreboard_showhealth" );
		if ( !m_pShowHealth )
			m_pShowHealth = gEngfuncs.pfnRegisterVariable( "scoreboard_showhealth", "1", FCVAR_ARCHIVE );
	}
	if ( !m_pShowMoney )
	{
		m_pShowMoney = gEngfuncs.pfnGetCvarPointer( "scoreboard_showmoney" );
		if ( !m_pShowMoney )
			m_pShowMoney = gEngfuncs.pfnRegisterVariable( "scoreboard_showmoney", "1", FCVAR_ARCHIVE );
	}
	if ( !m_pShortHeaders )
	{
		m_pShortHeaders = gEngfuncs.pfnGetCvarPointer( "scoreboard_shortheaders" );
		if ( !m_pShortHeaders )
			m_pShortHeaders = gEngfuncs.pfnRegisterVariable( "scoreboard_shortheaders", "0", FCVAR_ARCHIVE );
	}
	if ( !m_pShowAvatars )
	{
		m_pShowAvatars = gEngfuncs.pfnGetCvarPointer( "scoreboard_showavatars" );
		if ( !m_pShowAvatars )
			m_pShowAvatars = gEngfuncs.pfnRegisterVariable( "scoreboard_showavatars", "1", FCVAR_ARCHIVE );
	}

	m_bHealthColumnEnabled = false;
	m_bHealthUpdateReceived = false;
	m_bMoneyColumnEnabled = false;
	m_bMoneyUpdateReceived = false;
	m_bShortHeaders = (int)m_pShortHeaders->value != 0;
	m_bAvatarColumnEnabled = (int)m_pShowAvatars->value != 0;
	m_nAvatarColumnWidth = GetAvatarHeaderWidth();

	AddHeader();
	AddSection( 1, 1 );
	AddSection( 1, 2 );
	AddSection( 2, 3 );
	AddSection( 3, 4 );
	AddSection( 3, 5 );
}

void CCSClientScoreBoardDialog::UpdateTeamInfo()
{
	int i;
	for ( i = 1; i <= m_iNumTeams; ++i )
	{
		if ( !m_TeamInfo[i].scores_overriden )
			m_TeamInfo[i].frags = m_TeamInfo[i].deaths = 0;
		m_TeamInfo[i].ping = m_TeamInfo[i].packetloss = 0;
		m_TeamInfo[i].players = 0;
	}

	for ( i = 1; i < MAX_PLAYERS; ++i )
	{
		VGuiLibraryPlayer_t playerInfo = SB_GetPlayerInfo( i );
		if ( !playerInfo.name )
			continue;
		if ( playerInfo.teamnumber != 1 && playerInfo.teamnumber != 2 )
			continue;
		ScoreBoardTeamInfo &teamInfo = m_TeamInfo[playerInfo.teamnumber];
		teamInfo.ping += playerInfo.ping;
		teamInfo.packetloss += playerInfo.packetloss;
		teamInfo.ownteam = playerInfo.thisplayer;
		teamInfo.teamnumber = playerInfo.teamnumber;
		teamInfo.players++;
	}

	for ( i = 1; i <= m_iNumTeams; ++i )
	{
		m_TeamInfo[i].already_drawn = false;
		if ( m_TeamInfo[i].players > 0 )
		{
			m_TeamInfo[i].ping /= m_TeamInfo[i].players;
			m_TeamInfo[i].packetloss /= m_TeamInfo[i].players;
		}
	}

	for ( i = 1; i <= m_iNumTeams; ++i )
	{
		wchar_t *teamName;
		int sectionID;
		if ( m_TeamInfo[i].name && !stricmp( m_TeamInfo[i].name, "CT" ) )
		{
			teamName = localize()->Find( "#Cstrike_ScoreBoard_CT" );
			sectionID = 2;
		}
		else if ( m_TeamInfo[i].name && !stricmp( m_TeamInfo[i].name, "TERRORIST" ) )
		{
			teamName = localize()->Find( "#Cstrike_ScoreBoard_Ter" );
			sectionID = 1;
		}
		else
		{
			teamName = localize()->Find( "#Spectators" );
			sectionID = 3;
		}

		wchar_t name[64];
		wchar_t string1[1024];
		wchar_t wNumPlayers[6];
		swprintf( wNumPlayers, 6, L"%i", m_TeamInfo[i].players );
		if ( !teamName && m_TeamInfo[i].name )
		{
			localize()->ConvertANSIToUnicode( m_TeamInfo[i].name, name, sizeof( name ) );
			teamName = name;
		}
		if ( m_TeamInfo[i].players == 1 )
			localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Cstrike_ScoreBoard_Player" ), 2, teamName, wNumPlayers );
		else
			localize()->ConstructString( string1, sizeof( string1 ), localize()->Find( "#Cstrike_ScoreBoard_Players" ), 2, teamName, wNumPlayers );

		m_pPlayerList->ModifyColumn( sectionID, "name", string1, -1 );
		wchar_t val[6];
		swprintf( val, 6, L"%d", m_TeamInfo[i].frags );
		m_pPlayerList->ModifyColumn( sectionID, "frags", val, -1 );
		if ( m_TeamInfo[i].ping <= 0 )
			m_pPlayerList->ModifyColumn( sectionID, "ping", L"", -1 );
		else
		{
			swprintf( val, 6, L"%d", m_TeamInfo[i].ping );
			m_pPlayerList->ModifyColumn( sectionID, "ping", val, -1 );
		}
	}
}

void CCSClientScoreBoardDialog::AddHeader()
{
	m_pPlayerList->AddSection( 0, "", NULL );
	m_pPlayerList->SetSectionAlwaysVisible( 0, true );
	HFont hFallbackFont = scheme()->GetIScheme( GetScheme() )->GetFont( "DefaultVerySmallFallBack", false );

	m_pPlayerList->AddColumnToSection( 0, "avatar", "", 0, m_nAvatarColumnWidth, 0 );
	m_pPlayerList->AddColumnToSection( 0, "name", "", 0, GetNameHeaderWidth(), hFallbackFont );
	m_pPlayerList->AddColumnToSection( 0, "spacer1", "", 0, 5, 0 );
	m_pPlayerList->AddColumnToSection( 0, "class", "", 0, scheme()->GetProportionalScaledValue( 56 ), 0 );
	m_pPlayerList->AddColumnToSection( 0, "health", "", SectionedListPanel::COLUMN_RIGHT, 0, 0 );
	m_pPlayerList->AddColumnToSection( 0, "account", "", SectionedListPanel::COLUMN_RIGHT, 0, 0 );
	m_pPlayerList->AddColumnToSection( 0, "frags", GetScoreHeader(), SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 45, 0 ), 0 );
	m_pPlayerList->AddColumnToSection( 0, "deaths", GetDeathHeader(), SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 46, 0 ), 0 );
	m_pPlayerList->AddColumnToSection( 0, "ping", GetPingHeader(), SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 50, 0 ), 0 );
}

void CCSClientScoreBoardDialog::AddSection( int teamType, int teamNumber )
{
	HFont hFallbackFont = scheme()->GetIScheme( GetScheme() )->GetFont( "DefaultVerySmallFallBack", false );
	int nNameWidth = GetNameHeaderWidth();
	int sectionID = 0;

	if ( teamType == 1 )
	{
		if ( teamNumber == 1 )
			sectionID = 1;
		else if ( teamNumber == 2 )
			sectionID = 2;

		m_pPlayerList->AddSection( sectionID, "", StaticPlayerSortFunc );
		m_pPlayerList->AddColumnToSection( sectionID, "avatar", "", SectionedListPanel::COLUMN_IMAGE, m_nAvatarColumnWidth, 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "name", "", 0, nNameWidth, hFallbackFont );
		m_pPlayerList->AddColumnToSection( sectionID, "spacer1", "", 0, 5, 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "class", "", 0, scheme()->GetProportionalScaledValue( 56 ), 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "health", "", SectionedListPanel::COLUMN_RIGHT, 0, 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "account", "", SectionedListPanel::COLUMN_RIGHT, 0, 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "frags", "", SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 45, 0 ), 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "deaths", "", SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 46, 0 ), 0 );
		m_pPlayerList->AddColumnToSection( sectionID, "ping", "", SectionedListPanel::COLUMN_RIGHT, GetHeaderWidth( 50, 0 ), 0 );
		if ( teamNumber )
			m_pPlayerList->SetSectionFgColor( sectionID, GetTeamColor( teamNumber ) );
	}
	else if ( teamType == 2 )
	{
		m_pPlayerList->AddSection( 3, "", NULL );
		m_pPlayerList->AddColumnToSection( 3, "avatar", "", SectionedListPanel::COLUMN_IMAGE, m_nAvatarColumnWidth, 0 );
		m_pPlayerList->AddColumnToSection( 3, "name", "#Spectators", 0, nNameWidth, hFallbackFont );
	}
	else if ( teamType == 3 )
	{
		if ( teamNumber == 4 )
		{
			m_pPlayerList->AddSection( 4, "", NULL );
			m_pPlayerList->AddColumnToSection( 4, "score", "", 0, scheme()->GetProportionalScaledValue( 400 ), 0 );
		}
		else
		{
			m_pPlayerList->AddSection( 5, "", NULL );
			m_pPlayerList->AddColumnToSection( 5, "name", "#Career_TasksColon", 0, scheme()->GetProportionalScaledValue( 336 ), 0 );
			m_pPlayerList->AddColumnToSection( 5, "status", "#Career_Task_PartialTitle", 0, scheme()->GetProportionalScaledValue( 72 ), 0 );
		}
	}
}

bool CCSClientScoreBoardDialog::GetPlayerScoreInfo( int playerIndex, KeyValues *kv )
{
	if ( g_PlayerExtraInfo[playerIndex].teamnumber != 0 )
	{
		kv->SetInt( "deaths", g_PlayerExtraInfo[playerIndex].deaths );
		kv->SetInt( "frags", g_PlayerExtraInfo[playerIndex].frags );

		if ( g_PlayerInfoList[playerIndex].ping <= 0 )
		{
			const char *isBotString = gEngfuncs.PlayerInfo_ValueForKey( playerIndex, "*bot" );
			if ( isBotString && atoi( isBotString ) > 0 )
				kv->SetString( "ping", "BOT" );
			else
				kv->SetString( "ping", "" );
		}
		else
		{
			kv->SetInt( "ping", g_PlayerInfoList[playerIndex].ping );
		}

		if ( g_PlayerExtraInfo[playerIndex].sb_health >= 0 && !g_PlayerExtraInfo[playerIndex].dead )
		{
			if ( (int)m_pShowHealth->value )
			{
				char buf[128];
				snprintf( buf, sizeof( buf ), "%d", g_PlayerExtraInfo[playerIndex].sb_health );
				kv->SetString( "health", buf );
			}
			m_bHealthUpdateReceived = true;
		}
		if ( g_PlayerExtraInfo[playerIndex].sb_account >= 0 )
		{
			if ( (int)m_pShowMoney->value )
			{
				char buf[128];
				snprintf( buf, sizeof( buf ), "$%d", g_PlayerExtraInfo[playerIndex].sb_account );
				kv->SetString( "account", buf );
			}
			m_bMoneyUpdateReceived = true;
		}
	}

	kv->SetString( "name", g_PlayerInfoList[playerIndex].name );
	if ( g_PlayerExtraInfo[playerIndex].dead )
		kv->SetString( "class", "#Cstrike_DEAD" );
	else if ( g_PlayerExtraInfo[playerIndex].has_c4 &&
		(g_iTeamNumber == 1 || g_iTeamNumber == 0 || g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].dead) )
		kv->SetString( "class", "#Cstrike_BOMB" );
	else if ( g_PlayerExtraInfo[playerIndex].vip &&
		(g_iTeamNumber == 2 || g_iTeamNumber == 0 || g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].dead) )
		kv->SetString( "class", "#Cstrike_VIP" );
	else if ( g_PlayerExtraInfo[playerIndex].has_defuse_kit &&
		(g_iTeamNumber == 2 || g_iTeamNumber == 0 || g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].dead) )
		kv->SetString( "class", "#Cstrike_DEFUSE_KIT" );
	else
		kv->SetString( "class", "" );

	kv->SetInt( "playerIndex", playerIndex );
	return true;
}

void CCSClientScoreBoardDialog::UpdateHeaders()
{
	bool bShortHeaders = (int)m_pShortHeaders->value != 0;
	if ( bShortHeaders != m_bShortHeaders )
	{
		m_bShortHeaders = bShortHeaders;
		UpdateColumnInAllSections( "frags", GetScoreHeader(), GetHeaderWidth( 45, 0 ), false );
		UpdateColumnInAllSections( "deaths", GetDeathHeader(), GetHeaderWidth( 46, 0 ), false );
		UpdateColumnInAllSections( "ping", GetPingHeader(), GetHeaderWidth( 50, 0 ), false );
		if ( m_bHealthColumnEnabled )
			UpdateColumnInAllSections( "health", GetHealthHeader(), GetHeaderWidth( 41, 0 ), false );
		if ( m_bMoneyColumnEnabled )
			UpdateColumnInAllSections( "account", GetMoneyHeader(), GetHeaderWidth( 57, 57 ), false );

		UpdateColumnInAllSections( "name", L"", GetNameHeaderWidth(), false );
	}
}

void CCSClientScoreBoardDialog::UpdateColumnInAllSections( const char *pName, const wchar_t *headerText, int nWidth, bool bUpdateSpectator )
{
	m_pPlayerList->ModifyColumn( 0, pName, headerText, nWidth );
	m_pPlayerList->ModifyColumn( 1, pName, NULL, nWidth );
	m_pPlayerList->ModifyColumn( 2, pName, NULL, nWidth );
	if ( bUpdateSpectator )
		m_pPlayerList->ModifyColumn( 3, pName, NULL, nWidth );
}

void CCSClientScoreBoardDialog::UpdateOptionalColumns()
{
	bool bResizeNameColumn = false;

	bool bAvatarColumnEnabled = (int)m_pShowAvatars->value != 0;
	if ( bAvatarColumnEnabled != m_bAvatarColumnEnabled )
	{
		m_bAvatarColumnEnabled = bAvatarColumnEnabled;
		bResizeNameColumn = true;
	}

	int nAvatarColumnWidth = GetAvatarHeaderWidth();
	if ( nAvatarColumnWidth != m_nAvatarColumnWidth )
	{
		UpdateColumnInAllSections( "avatar", NULL, nAvatarColumnWidth, true );
		m_nAvatarColumnWidth = nAvatarColumnWidth;
		bResizeNameColumn = true;
	}

	bool bHealthColumnEnabled = m_bHealthUpdateReceived && (int)m_pShowHealth->value != 0;
	if ( bHealthColumnEnabled != m_bHealthColumnEnabled )
	{
		const wchar_t *pCaption = bHealthColumnEnabled ? GetHealthHeader() : L"";
		int nColumnWidth = bHealthColumnEnabled ? GetHeaderWidth( 41, 0 ) : 0;
		UpdateColumnInAllSections( "health", pCaption, nColumnWidth, false );
		m_bHealthColumnEnabled = bHealthColumnEnabled;
		bResizeNameColumn = true;
	}

	bool bMoneyColumnEnabled = m_bMoneyUpdateReceived && (int)m_pShowMoney->value != 0;
	if ( bMoneyColumnEnabled != m_bMoneyColumnEnabled )
	{
		const wchar_t *pCaption = bMoneyColumnEnabled ? GetMoneyHeader() : L"";
		int nColumnWidth = bMoneyColumnEnabled ? GetHeaderWidth( 57, 57 ) : 0;
		UpdateColumnInAllSections( "account", pCaption, nColumnWidth, false );
		m_bMoneyColumnEnabled = bMoneyColumnEnabled;
		bResizeNameColumn = true;
	}

	if ( bResizeNameColumn )
		UpdateColumnInAllSections( "name", NULL, GetNameHeaderWidth(), false );
}

bool CCSClientScoreBoardDialog::ShowAvatars()
{
	return m_bAvatarColumnEnabled;
}

void CCSClientScoreBoardDialog::UpdatePlayerInfo()
{
	int i;
	m_iSectionId = 0;
	int selectedRow = -1;
	bool isDeveloper = gEngfuncs.pfnGetCvarFloat( "developer" ) != 0;

	m_pPlayerList->SetSectionFgColor( 1, GetTeamColor( 1 ) );
	m_pPlayerList->SetSectionFgColor( 2, GetTeamColor( 2 ) );

	int iPlayersToShow = 0;
	for ( i = 1; i < MAX_PLAYERS; i++ )
	{
		VGuiLibraryPlayer_t playerInfo = SB_GetPlayerInfo( i );
		if ( !playerInfo.name )
			continue;
		if ( i >= SB_GetMaxPlayers() )
			continue;
		++iPlayersToShow;
	}
	m_iPlayersToShow = iPlayersToShow;

	if ( m_iPlayersToShow >= 24 )
		m_pPlayerList->OverrideLineSpacing( 11 );
	else if ( m_iPlayersToShow >= 18 )
		m_pPlayerList->OverrideLineSpacing( 15 );
	else
		m_pPlayerList->OverrideLineSpacing( 21 );

	UpdateOptionalColumns();
	UpdateHeaders();

	for ( i = 1; i < MAX_PLAYERS; i++ )
	{
		VGuiLibraryPlayer_t playerInfo = SB_GetPlayerInfo( i );
		if ( playerInfo.name && i < SB_GetMaxPlayers() )
		{
			KeyValues *playerData = new KeyValues( "data" );
			GetPlayerScoreInfo( i, playerData );
			UpdatePlayerAvatar( i, playerData );

			const char *oldName = playerData->GetString( "name" );
			int bufsize = strlen( oldName ) * 2;
			char *newName = (char *)malloc( bufsize );
			gViewPortInterface->MakeSafeName( oldName, newName, bufsize );
			playerData->SetString( "name", newName );
			free( newName );

			int itemID = FindItemIDForPlayerIndex( i );
			int sectionID = playerInfo.teamnumber;
			if ( sectionID == 0 )
				sectionID = 3;
			if ( playerInfo.thisplayer )
				selectedRow = itemID;
			if ( itemID == -1 )
				itemID = m_pPlayerList->AddItem( sectionID, playerData );
			else
				m_pPlayerList->ModifyItem( itemID, sectionID, playerData );

			m_pPlayerList->SetItemFgColor( itemID, GetTeamColor( playerInfo.teamnumber ) );
			playerData->deleteThis();
		}
		else
		{
			int itemID = FindItemIDForPlayerIndex( i );
			if ( itemID != -1 )
				m_pPlayerList->RemoveItem( itemID );
		}
	}
	if ( selectedRow != -1 )
		m_pPlayerList->SetSelectedItem( selectedRow );

	if ( !g_pCareerUI || !g_pCareerUI->IsPlayingMatch() )
	{
		m_pPlayerList->SetSectionAlwaysVisible( 4, false );
		m_pPlayerList->SetSectionAlwaysVisible( 5, false );
		return;
	}

	const int NumBufLen = 6;
	const int BufLen = 512;
	char ascii[BufLen];
	wchar_t tmpBuf[BufLen];
	wchar_t numBuf[NumBufLen];
	wchar_t ctBuf[BufLen];
	wchar_t terBuf[BufLen];

	swprintf( numBuf, NumBufLen, L"%d", m_TeamInfo[2].frags );
	localize()->ConstructString( ctBuf, sizeof( ctBuf ), localize()->Find( "#Career_RoundWinsCT" ), 1, numBuf );
	swprintf( numBuf, NumBufLen, L"%d", m_TeamInfo[1].frags );
	localize()->ConstructString( terBuf, sizeof( terBuf ), localize()->Find( "#Career_RoundWinsT" ), 1, numBuf );

	int len = BufLen;
	BufWPrintf( tmpBuf, len, L"%ls   %ls", ctBuf, terBuf );
	m_pPlayerList->ModifyColumn( 4, "score", tmpBuf, -1 );
	m_pPlayerList->SetSectionAlwaysVisible( 4, true );
	m_pPlayerList->SetSectionAlwaysVisible( 5, true );

	ITaskVec *tv = g_pCareerUI->GetCurrentTaskVec();
	int itemNum = SB_GetMaxPlayers();
	for ( ITaskVecIt it = tv->begin(); it != tv->end(); ++it )
	{
		ICareerTask *task = *it;
		const wchar_t *unicodeTaskName = task->GetLocalizedTaskName();
		wchar_t unicodeTaskLine[2][BufLen] = { L"", L"      " };
		bool twoLines = false;
		if ( !unicodeTaskName )
			continue;

		++itemNum;
		m_pTaskLabel->SetText( unicodeTaskName );
		m_pTaskLabel->SizeToContents();
		int originalLength = wcslen( unicodeTaskName );
		const wchar_t *s = unicodeTaskName + originalLength;
		while ( true )
		{
			int labelWide, labelTall;
			m_pTaskLabel->GetSize( labelWide, labelTall );
			if ( labelWide <= scheme()->GetProportionalScaledValue( 331 ) )
				break;

			while ( s && !iswspace( *s ) && s > unicodeTaskName )
				--s;
			--s;
			wcsncpy( unicodeTaskLine[0], unicodeTaskName, s - unicodeTaskName + 1 );
			unicodeTaskLine[0][s - unicodeTaskName + 1] = 0;
			wcscpy( unicodeTaskLine[1] + 6, s + 2 );
			twoLines = true;
			m_pTaskLabel->SetText( unicodeTaskLine[0] );
			m_pTaskLabel->SizeToContents();
		}

		int sectionID = 5;
		wchar_t partialStr[BufLen] = L"";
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
				{
					int roundTimeInSeconds = g_pCareerUI->GetRoundTimeLength();
					float timeRemaining = gHUD.m_roundTimer.m_flTimeEnd - gHUD.m_flTime;
					float elapsedTime = roundTimeInSeconds - timeRemaining;
					bool localPlayerIsDead = gViewPortInterface->IsSpectatorGUIVisible();
					if ( elapsedTime < task->GetRepeat() && !(localPlayerIsDead && task->MustSurvive()) )
					{
						timeRemaining = task->GetRepeat() - elapsedTime;
						sprintf( ascii, "%d:%2.2d", (int)timeRemaining / 60, (int)timeRemaining % 60 );
						localize()->ConvertANSIToUnicode( ascii, tmpBuf, sizeof( tmpBuf ) );
						localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialRemaining" ), 1, tmpBuf );
					}
					else
						localize()->ConstructString( partialStr, sizeof( partialStr ), localize()->Find( "#Career_Task_PartialIncomplete" ), 0 );
				}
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

		KeyValues *playerData = new KeyValues( "data" );
		if ( twoLines )
			playerData->SetWString( "name", unicodeTaskLine[0] );
		else
			playerData->SetWString( "name", unicodeTaskName );
		playerData->SetWString( "status", partialStr );
		playerData->SetInt( "playerIndex", itemNum );

		int itemID = FindItemIDForPlayerIndex( itemNum );
		if ( itemID == -1 )
			itemID = m_pPlayerList->AddItem( sectionID, playerData );
		else
			m_pPlayerList->ModifyItem( itemID, sectionID, playerData );

		if ( task->IsComplete() )
			m_pPlayerList->SetItemFgColor( itemID, Color( 20, 192, 20, 255 ) );
		else
			m_pPlayerList->SetItemFgColor( itemID, GetTeamColor( 3 ) );

		if ( twoLines )
		{
			++itemNum;
			playerData->SetWString( "name", unicodeTaskLine[1] );
			playerData->SetWString( "status", L"" );
			playerData->SetInt( "playerIndex", itemNum );
			int itemID = FindItemIDForPlayerIndex( itemNum );
			if ( itemID == -1 )
				itemID = m_pPlayerList->AddItem( sectionID, playerData );
			else
				m_pPlayerList->ModifyItem( itemID, sectionID, playerData );

			if ( task->IsComplete() )
				m_pPlayerList->SetItemFgColor( itemID, Color( 20, 192, 20, 255 ) );
			else
				m_pPlayerList->SetItemFgColor( itemID, GetTeamColor( 3 ) );
		}
		playerData->deleteThis();
	}
}

void CCSClientScoreBoardDialog::UpdatePlayerAvatar( int playerIndex, KeyValues *kv )
{
	if ( ShowAvatars() && kv && SteamFriends() && SteamUtils() && m_pImageList )
	{
		VGuiLibraryPlayer_t playerInfo = gViewPortInterface->GetClientDllInterface()->GetPlayerInfo( playerIndex );
		if ( playerInfo.m_nSteamID )
		{
			CSteamID steamIDForPlayer( playerInfo.m_nSteamID );
			int iAvatar = SteamFriends()->GetMediumFriendAvatar( steamIDForPlayer );
			if ( !m_pImageList->IsValidIndex( m_iImageAvatars[playerIndex].m_iImageList ) ||
				!m_iImageAvatars[playerIndex].m_iImageList || iAvatar != m_iImageAvatars[playerIndex].m_iAvatar )
			{
				int nAvatarHeight = GetAvatarHeightForScreenHeight( -1 );
				m_iImageAvatars[playerIndex].m_iAvatar = iAvatar;
				CAvatarImage *pImage = new CAvatarImage( scheme()->GetImage( "resource/icon_blocked", true ),
					scheme()->GetImage( "resource/icon_friend_indicator_scoreboard", true ) );
				pImage->SetAvatarSize( nAvatarHeight, nAvatarHeight );
				pImage->SetAvatarSteamID( steamIDForPlayer );
				m_iImageAvatars[playerIndex].m_iImageList = m_pImageList->AddImage( pImage );
			}

			if ( m_iImageAvatars[playerIndex].m_iImageList > 0 && m_pImageList->IsValidIndex( m_iImageAvatars[playerIndex].m_iImageList ) )
			{
				kv->SetInt( "avatar", m_iImageAvatars[playerIndex].m_iImageList );
				CAvatarImage *pAvIm = (CAvatarImage *)m_pImageList->GetImage( m_iImageAvatars[playerIndex].m_iImageList );
				if ( pAvIm )
				{
					int nAvatarHeight = GetAvatarHeightForScreenHeight( -1 );
					pAvIm->SetAvatarSize( nAvatarHeight, nAvatarHeight );
					pAvIm->UpdateFriendStatus();
				}
			}
		}
	}
}

Color CCSClientScoreBoardDialog::GetTeamColor( int teamNumber )
{
	return CClientScoreBoardDialog::GetTeamColor( teamNumber );
}

void CCSClientScoreBoardDialog::DeathMsg( int killer, int victim )
{
	if ( victim )
	{
		g_PlayerExtraInfo[victim].dead = true;
		g_PlayerExtraInfo[victim].has_c4 = 0;
		g_PlayerExtraInfo[victim].has_defuse_kit = 0;
	}
}

const wchar_t *CCSClientScoreBoardDialog::GetHealthHeader()
{
	return m_bShortHeaders ? L"HP" : localize()->Find( "#CStrike_HEALTH" );
}

const wchar_t *CCSClientScoreBoardDialog::GetMoneyHeader()
{
	return m_bShortHeaders ? L"$" : localize()->Find( "#CStrike_ACCOUNT" );
}

const wchar_t *CCSClientScoreBoardDialog::GetScoreHeader()
{
	return m_bShortHeaders ? L"S" : localize()->Find( "#PlayerScore" );
}

const wchar_t *CCSClientScoreBoardDialog::GetDeathHeader()
{
	return m_bShortHeaders ? L"D" : localize()->Find( "#PlayerDeath" );
}

const wchar_t *CCSClientScoreBoardDialog::GetPingHeader()
{
	return m_bShortHeaders ? L"Ping" : localize()->Find( "#PlayerPing" );
}

int CCSClientScoreBoardDialog::GetHeaderWidth( int nMaxWidth, int nMinWidth )
{
	return scheme()->GetProportionalScaledValue( GetHeaderWidthNoScale( nMaxWidth, nMinWidth ) );
}

int CCSClientScoreBoardDialog::GetHeaderWidthNoScale( int nMaxWidth, int nMinWidth )
{
	if ( m_bShortHeaders )
		nMaxWidth = nMaxWidth < 38 ? nMaxWidth : 38;
	if ( nMaxWidth < nMinWidth )
		nMaxWidth = nMinWidth;
	return nMaxWidth;
}

int CCSClientScoreBoardDialog::GetNameHeaderWidth()
{
	int nNameWidth = 209;

	nNameWidth += 45 - GetHeaderWidthNoScale( 45, 0 );
	nNameWidth += 46 - GetHeaderWidthNoScale( 46, 0 );
	nNameWidth += 50 - GetHeaderWidthNoScale( 50, 0 );

	int nHealthWidth = GetHeaderWidthNoScale( 41, 0 );
	if ( m_bHealthColumnEnabled )
		nHealthWidth = 41 - nHealthWidth;
	nNameWidth += nHealthWidth;

	int nMoneyWidth = GetHeaderWidthNoScale( 57, 57 );
	if ( m_bMoneyColumnEnabled )
		nMoneyWidth = 57 - nMoneyWidth;
	nNameWidth += nMoneyWidth;

	nNameWidth = scheme()->GetProportionalScaledValue( nNameWidth );
	return nNameWidth - m_nAvatarColumnWidth;
}

int CCSClientScoreBoardDialog::GetAvatarHeightForScreenHeight( int nScreenHeight )
{
	if ( nScreenHeight < 0 )
	{
		int screenWide, screenHeight;
		surface()->GetScreenSize( screenWide, screenHeight );
		nScreenHeight = screenHeight;
	}
	int nAvatarHeight = 32;
	if ( nScreenHeight < 600 )
		nAvatarHeight = 21;
	else if ( nScreenHeight < 768 )
		nAvatarHeight = 23;

	if ( m_iPlayersToShow >= 24 )
		nAvatarHeight = (int)( nAvatarHeight * 0.55 );
	else if ( m_iPlayersToShow >= 18 )
		nAvatarHeight = (int)( nAvatarHeight * 0.7 + 0.5 );
	return nAvatarHeight;
}

// Keep the height calculation inline here so Scout emits the avatar and section methods in order.
HLSDK_FLATTEN int CCSClientScoreBoardDialog::GetAvatarHeaderWidth()
{
	if ( ShowAvatars() )
		return (int)( GetAvatarHeightForScreenHeight( -1 ) * 1.75f );

	return 0;
}
