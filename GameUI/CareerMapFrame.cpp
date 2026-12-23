#include "CareerMapFrame.h"
#include "CareerGame.h"
#include "ImageButton.h"
#include "DottedLabel.h"
#include "Taskbar.h"
#include "EngineInterface.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/RichText.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/MessageBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include <wchar.h>
#include "shared_util.h"
#include <stdio.h>
#include <string.h>
#include "../common/stricmp.h"
#include <algorithm>

using namespace vgui2;

const int FillPaddingSel = 1;
const int ImagePadding = 1;
const int FillPadding = 4;

void ShowCareerMapDescription( RichText *pText, CCareerMap *pMap, Color normalColor, Color friendlyFireColor )
{
	if ( !pText )
		return;
	if ( !pMap )
	{
		pText->SetText( L"" );
		return;
	}
	const int DescLen = 2048;
	wchar_t str[DescLen] = L"";
	const CharacterVec &bots = pMap->GetBotList();
	int numBots = pMap->GetCurrentEnemyCount();
	CharacterVecCIt cIt;
	char intStr[6] = { 0 };
	wchar_t intWStr[6];
	snprintf( intStr, sizeof( intStr ), "%d", numBots );
	localize()->ConvertANSIToUnicode( intStr, intWStr, sizeof( intWStr ) );
	if ( numBots == 1 )
	{
		wchar_t *singleEnemyString = localize()->Find( "#Career_EnemyListSingle" );
		if ( singleEnemyString )
			wcsncat( str, singleEnemyString, DescLen );
		else
		{
			wchar_t *enemyListStr = localize()->Find( "#Career_EnemyList" );
			localize()->ConstructString( str, DescLen, enemyListStr, 1, intWStr );
		}
	}
	else
	{
		wchar_t *enemyListStr = localize()->Find( "#Career_EnemyList" );
		localize()->ConstructString( str, DescLen, enemyListStr, 1, intWStr );
	}
	wcsncat( str, L"\n", DescLen );
	int botsSeen = 0;
	char botStr[64];
	wchar_t botWStr[64];
	bool needSeparator = false;
	for ( cIt = bots.begin(); ( cIt != bots.end() && botsSeen++ < numBots ) > 0; ++cIt )
	{
		if ( needSeparator )
			wcsncat( str, localize()->Find( "#Career_EnemyListSeparator" ), DescLen );
		needSeparator = true;
		const CCareerCharacter *pChar = *cIt;
		snprintf( botStr, sizeof( botStr ), " %s", pChar->GetName() );
		localize()->ConvertANSIToUnicode( botStr, botWStr, sizeof( botWStr ) );
		wcsncat( str, botWStr, DescLen );
	}
	wcsncat( str, L"\n\n", DescLen );
	wcsncat( str, localize()->Find( "#Career_TasksColon" ), DescLen );
	wcsncat( str, L"\n", DescLen );
	ITaskVec *tv = pMap->GetTasks();
	for ( ITaskVecIt it = tv->begin(); it != tv->end(); ++it )
	{
		ICareerTask *task = *it;
		if ( wcslen( task->GetLocalizedTaskNameWithCompletion() ) )
		{
			wcsncat( str, task->GetLocalizedTaskNameWithCompletion(), DescLen );
			wcsncat( str, L"\n", DescLen );
		}
	}
	pText->SetText( L"" );
	pText->InsertColorChange( normalColor );
	pText->InsertString( str );
	if ( pMap->AreTeammatesAllowed() )
	{
		if ( pMap->IsFriendlyFireOn() )
		{
			pText->InsertColorChange( friendlyFireColor );
			pText->InsertString( "#Career_FriendlyFireOn" );
		}
	}
	else
	{
		pText->InsertColorChange( friendlyFireColor );
		pText->InsertString( "#Career_NoTeammates" );
	}
}

class CMapButton : public CImageButton
{
private:
	enum
	{
		IMAGE_UNLOCKED = 0,
		IMAGE_LOCKED = 1,
		IMAGE_MAX = 2,
	};
	struct bimage_t
	{
		int imageID;
		int width;
		int height;
	};
	CCareerMapFrame *m_pParent;
	Color m_activeColor;
	Color m_inactiveColor;
	Color m_defeatedColor;
	Color m_armedColor;
	Color m_depressedColor;
	Color m_disabledColor;
	bool m_bActive;
	bool m_bDefeated;
	char *m_pMapName;
	bool m_ignoreDoubleClicks;
	TextImage *m_pDefeatedText;
	bimage_t m_ImageID[IMAGE_MAX];
public:
	CMapButton( CCareerMapFrame *parent, const char *panelName, const char *text, const char *mapName );
	virtual ~CMapButton();
	void SetActive( bool val );
	void SetDefeated( bool val );
	void SetMapName( const char *mapName );
	void IgnoreDoubleClick() { m_ignoreDoubleClicks = true; }
	virtual Color GetBgColor();
	virtual Color GetImageColor();
	virtual void OnMouseDoublePressed( MouseCode mouseCode );
	virtual void OnMousePressed( MouseCode mouseCode );
	virtual void PaintBorder();
	virtual void DrawFocusBorder( int tx0, int ty0, int tx1, int ty1 ) {}
	virtual void PaintBackground();
	virtual void ApplySchemeSettings( IScheme *pScheme );
};

CMapButton::CMapButton( CCareerMapFrame *parent, const char *panelName, const char *text, const char *mapName )
	: CImageButton( parent, panelName, text )
{
	m_pParent = parent;
	m_bActive = false;
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	m_activeColor = GetSchemeColor( "MapActiveBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_disabledColor = GetSchemeColor( "MapDisabledBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_armedColor = GetSchemeColor( "MapArmedBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_depressedColor = GetSchemeColor( "MapDepressedBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_inactiveColor = GetSchemeColor( "MapInactiveBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_defeatedColor = GetSchemeColor( "MapDefeatedBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_pMapName = CloneString( mapName );
	m_ignoreDoubleClicks = false;
	m_ImageID[IMAGE_UNLOCKED].imageID = surface()->CreateNewTextureID( false );
	surface()->DrawSetTextureFile( m_ImageID[IMAGE_UNLOCKED].imageID, "gfx/career/Checkbox_Unlocked", 0, false );
	surface()->DrawGetTextureSize( m_ImageID[IMAGE_UNLOCKED].imageID, m_ImageID[IMAGE_UNLOCKED].width, m_ImageID[IMAGE_UNLOCKED].height );
	m_ImageID[IMAGE_LOCKED].imageID = surface()->CreateNewTextureID( false );
	surface()->DrawSetTextureFile( m_ImageID[IMAGE_LOCKED].imageID, "gfx/career/Lock", 0, false );
	surface()->DrawGetTextureSize( m_ImageID[IMAGE_LOCKED].imageID, m_ImageID[IMAGE_LOCKED].width, m_ImageID[IMAGE_LOCKED].height );
	m_ImageID[IMAGE_LOCKED].width = GetProportionalScaledValue( m_ImageID[IMAGE_LOCKED].width );
	m_ImageID[IMAGE_LOCKED].height = GetProportionalScaledValue( m_ImageID[IMAGE_LOCKED].height );
	m_pDefeatedText = new TextImage( "" );
}

CMapButton::~CMapButton()
{
	delete [] m_pMapName;
	delete m_pDefeatedText;
}

void CMapButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetArmedSound( "sound/UI/buttonrollover.wav" );
	SetDepressedSound( "sound/UI/buttonclick.wav" );
	SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	m_pDefeatedText->SetText( "#Career_Secured" );
	m_pDefeatedText->SetColor( GetSchemeColor( "SelectedMap", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pDefeatedText->SetFont( pScheme->GetFontEx( "MapComplete", IsProportional(), IsHDProportional() ) );
	m_pDefeatedText->ResizeImageToContent();
}

void CMapButton::PaintBackground()
{
	CImageButton::PaintBackground();
	int id = IMAGE_LOCKED;
	if ( TheCareerGame->GetPlayableMap( m_pMapName ) )
	{
		id = IMAGE_UNLOCKED;
		if ( m_bDefeated )
		{
			int wide, tall, textWide, textTall;
			GetSize( wide, tall );
			m_pDefeatedText->GetSize( textWide, textTall );
			m_pDefeatedText->SetPos( ( wide - textWide ) / 2, ( tall - textTall ) / 2 );
			m_pDefeatedText->Paint();
		}
	}
	else
	{
		int x, y, w, h;
		GetSize( w, h );
		x = w - 2 - m_ImageID[id].width;
		y = h - 2 - m_ImageID[id].height;
		if ( m_bActive )
		{
			x -= FillPadding;
			y -= FillPadding;
		}
		w = x + m_ImageID[id].width;
		h = y + m_ImageID[id].height;
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawSetTexture( m_ImageID[id].imageID );
		surface()->DrawTexturedRect( x, y, w, h );
	}
}

void CMapButton::SetMapName( const char *mapName )
{
	delete [] m_pMapName;
	m_pMapName = CloneString( mapName );
}

void CMapButton::PaintBorder()
{
	Panel::PaintBorder();
	Color col;
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( IsArmed() || m_bActive )
		col = pScheme->GetColor( "SelectedMap", col );
	else
		col = pScheme->GetColor( "BorderBright", col );
	surface()->DrawSetColor( col );
	int w, h, x, y;
	int size = m_bActive ? 4 : 1;
	GetBounds( x, y, w, h );
	surface()->DrawFilledRect( 0, 0, w, size );
	surface()->DrawFilledRect( 0, 0, size, h );
	surface()->DrawFilledRect( w - size, 0, w, h );
	surface()->DrawFilledRect( 0, h - size, w, h );
}

void CMapButton::SetActive( bool val )
{
	if ( val )
	{
		SetFillPadding( FillPaddingSel );
		m_pParent->ShowMapDescription( TheCareerGame->GetMap( m_pMapName ) );
		if ( m_pParent && TheCareerGame->GetPlayableMap( m_pMapName ) )
			TheCareerGame->SetLastMap( m_pMapName );
		m_pParent->GetNextButton()->SetEnabled( TheCareerGame->GetPlayableMap( m_pMapName ) != NULL );
	}
	else
		SetFillPadding( FillPadding );
	m_bActive = val;
	InvalidateLayout( false, false );
}

void CMapButton::SetDefeated( bool val )
{
	m_bDefeated = val;
	InvalidateLayout( false, false );
}

Color CMapButton::GetBgColor()
{
	if ( !TheCareerGame->GetPlayableMap( m_pMapName ) )
		return m_disabledColor;
	if ( !IsEnabled() )
		return m_disabledColor;
	if ( IsDepressed() )
		return m_depressedColor;
	if ( IsArmed() )
		return m_armedColor;
	if ( m_bActive )
		return m_activeColor;
	if ( m_bDefeated )
		return m_defeatedColor;
	return m_inactiveColor;
}

Color CMapButton::GetImageColor()
{
	if ( !TheCareerGame->GetPlayableMap( m_pMapName ) )
		return m_disabledColor;
	if ( !IsEnabled() )
		return m_disabledColor;
	if ( IsDepressed() )
		return m_depressedColor;
	if ( IsArmed() )
		return m_armedColor;
	if ( m_bDefeated )
		return m_defeatedColor;
	if ( m_bActive )
		return m_activeColor;
	return m_inactiveColor;
}

void CMapButton::OnMouseDoublePressed( MouseCode mouseCode )
{
	if ( IsEnabled() )
	{
		if ( mouseCode == MOUSE_LEFT && !m_ignoreDoubleClicks )
		{
			if ( m_pParent && TheCareerGame->GetPlayableMap( m_pMapName ) )
			{
				TheCareerGame->SetLastMap( m_pMapName );
				m_pParent->OnCommand( "next" );
				return;
			}
			m_ignoreDoubleClicks = false;
		}
		Button::OnMouseDoublePressed( mouseCode );
	}
}

void CMapButton::OnMousePressed( MouseCode mouseCode )
{
	if ( IsEnabled() )
	{
		if ( mouseCode == MOUSE_LEFT )
			m_ignoreDoubleClicks = false;
		Button::OnMousePressed( mouseCode );
	}
}

CCareerMapFrame::CCareerMapFrame( Panel *parent ) : CCareerBaseFrame( parent, "CareerMapFrame", false )
{
	int i;
	SetTitle( "#Career_Map_Frame", true );
	for ( i = 0; i < NUM_TRIPLETS; ++i )
		for ( int j = 0; j < 3; ++j )
			m_pMapButton[i][j] = NULL;
	m_pMapSelectionBackground = new CDottedBgLabel( this, "MapSelectionBackground", "", 0, 0, 0 );
	m_pMapSelectionBackground->SetTextInset( 2, 2 );
	m_pMapDescriptionBackground = new CDottedBgLabel( this, "MapDescriptionBackground", "", 0, 0, 0 );
	m_pMapDescriptionBackground->SetTextInset( 2, 2 );
	m_pMapDesc = new RichText( this, "LabelMapDesc", true );
	m_pMapDesc->SetVerticalScrollbar( false );
	m_pMapName = new Label( this, "LabelMapName", "" );
	m_pNextButton = new CCareerButton( this, "ButtonNext", "#Career_MapNext", "gfx/career/icon_forward", true );
	m_pPlayButton = new CCareerButton( this, "ButtonPlay", "#Career_Start", "gfx/career/icon_forward", true );
	m_pCancelButton = new CCareerButton( this, "ButtonCancel", "#Career_Cancel", "gfx/career/icon_cancel", false );
	m_buttons.PutElement( m_pNextButton );
	m_buttons.PutElement( m_pPlayButton );
	m_buttons.PutElement( m_pCancelButton );
	const int spacingX = 10;
	const int spacingY = 10;
	const int startX = 25;
	const int startY = 90;
	const int width = 75;
	const int height = 75;
	const int BufLen = 64;
	char buf[BufLen];
	for ( i = 0; i < NUM_TRIPLETS; ++i )
	{
		snprintf( buf, BufLen, "TripletBorder%d", i );
		if ( i == 1 )
		{
			CDottedBgLabel *pDottedLabel = new CDottedBgLabel( this, buf, "", 1000, 0, 0 );
			IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
			Color col = pScheme->GetColor( "ActiveTriplet", Color( 0, 0, 0, 255 ) );
			pDottedLabel->SetColor( col );
			m_pTripletBorder[i] = pDottedLabel;
		}
		else
			m_pTripletBorder[i] = new Label( this, buf, "" );
		snprintf( buf, BufLen, "TripletStatus%d", i );
		m_pTripletStatus[i] = new Label( this, buf, "" );
	}
	for ( int tripletNum = 0; tripletNum < NUM_TRIPLETS; ++tripletNum )
	{
		for ( int mapNum = 0; mapNum < 3; ++mapNum )
		{
			snprintf( buf, BufLen, "Map_%d_%d", tripletNum, mapNum );
			CMapButton *pButton = new CMapButton( this, buf, "", "" );
			pButton->SetContentAlignment( Label::a_northwest );
			pButton->SetEnabled( false );
			pButton->SetTabPosition( 0 );
			pButton->SetImagePadding( ImagePadding );
			pButton->SetFillPadding( FillPadding );
			m_pMapButton[tripletNum][mapNum] = pButton;
		}
	}
	m_pMapScroll = new ScrollBar( this, "MapScrollbar", false );
	m_buttons.PutElement( m_pMapScroll->GetButton( 0 ) );
	m_buttons.PutElement( m_pMapScroll->GetButton( 1 ) );
	new vgui2::CBitmapImagePanel( this, "TitlePanel", "gfx/career/Logo_CSCZ_Big" );
	new vgui2::CBitmapImagePanel( this, "SelectLocationPanel", "gfx/career/hed_selectlocation" );
	m_pMapImage = new vgui2::CBitmapImagePanel( this, "MapImagePanel", "resource/game_menu" );
	for ( i = 0; i < 4; ++i )
	{
		snprintf( buf, BufLen, "MedalPanel%d", i );
		m_pMedalImage[i] = new vgui2::CBitmapImagePanel( this, buf, "" );
	}
	LoadControlSettings( "Resource/CareerMapFrame.res", NULL );
	m_numTriplets = TheCareerGame->GetMaps().size();
	m_pMapScroll->SetVisible( true );
	m_pMapScroll->AddActionSignalTarget( this );
	m_pMapScroll->SetRange( 0, m_numTriplets );
	m_pMapScroll->SetRangeWindow( 1 );
	m_pMapScroll->SetButtonPressedScrollValue( 1 );
	m_pMapScroll->SetSize( m_pMapScroll->GetWide(), 18 );
	m_lastTripletActive = -1;
	m_activeMapOffset = 0;
}

CCareerMapFrame::~CCareerMapFrame()
{
}

void CCareerMapFrame::ApplySchemeSettings( IScheme *pScheme )
{
	CCareerBaseFrame::ApplySchemeSettings( pScheme );
	m_pMapImage->SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	Color mapColor( 0, 0, 0, 0 );
	mapColor = pScheme->GetColor( "MapText", mapColor );
	m_pMapName->SetFgColor( mapColor );
	m_pMapDesc->SetFgColor( mapColor );
	m_pMapDesc->SetBgColor( Color( 0, 0, 0, 0 ) );
	m_pMapSelectionBackground->SetBgColor( pScheme->GetColor( "ControlDarkBG", Color( 0, 0, 0, 0 ) ) );
	m_pMapDescriptionBackground->SetBgColor( pScheme->GetColor( "ControlDarkBG", Color( 0, 0, 0, 0 ) ) );
	Button *pButton = m_pMapScroll->GetButton( 0 );
	pButton->SetArmedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDepressedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDefaultColor( pButton->GetFgColor(), pButton->GetBgColor() );
	pButton = m_pMapScroll->GetButton( 1 );
	pButton->SetArmedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDepressedColor( pButton->GetSchemeColor( "DimBaseText", pScheme ), pButton->GetBgColor() );
	pButton->SetDefaultColor( pButton->GetFgColor(), pButton->GetBgColor() );
	m_pMapDesc->SetBorder( NULL );
	m_friendlyFireColor = pScheme->GetColor( "FriendlyFire", Color( 255, 255, 255, 255 ) );
	m_mapDescriptionColor = pScheme->GetColor( "MapText", Color( 255, 255, 255, 255 ) );
	m_pMapScroll->SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
}

MessageMapItem_t CCareerMapFrame::m_MessageMap[1] =
{
	{ "ScrollBarSliderMoved", (MessageFunc_t)&CCareerMapFrame::OnSliderMoved, 1, DATATYPE_INT, "position", DATATYPE_VOID, NULL, 0, 0, 0 }
};

PanelMap_t CCareerMapFrame::m_PanelMap =
{
	m_MessageMap, 1, "CCareerMapFrame", &Panel::m_PanelMap, 0
};

PanelMap_t *CCareerMapFrame::GetPanelMap()
{
	return &m_PanelMap;
}

void CCareerMapFrame::OnSliderMoved( int position )
{
	position = std::max( 0, std::min( position, m_numTriplets - 1 ) );
	if ( m_lastTripletActive == position )
		return;
	InvalidateLayout( false, false );
	Repaint();
	m_lastTripletActive = position;
	if ( !m_numTriplets )
		return;
	if ( m_lastTripletActive == 0 )
	{
		for ( int i = 0; i < 3; ++i )
			m_pMapButton[0][i]->SetVisible( false );
		m_pTripletBorder[0]->SetVisible( false );
		m_pTripletStatus[0]->SetVisible( false );
	}
	else if ( m_lastTripletActive == m_numTriplets - 1 )
	{
		for ( int i = 0; i < 3; ++i )
			m_pMapButton[2][i]->SetVisible( false );
		m_pTripletBorder[2]->SetVisible( false );
		m_pTripletStatus[2]->SetVisible( false );
	}
	if ( m_lastTripletActive != 0 )
	{
		for ( int i = 0; i < 3; ++i )
			m_pMapButton[0][i]->SetVisible( true );
		m_pTripletBorder[0]->SetVisible( true );
		m_pTripletStatus[0]->SetVisible( true );
	}
	if ( m_lastTripletActive != m_numTriplets - 1 )
	{
		for ( int i = 0; i < 3; ++i )
			m_pMapButton[2][i]->SetVisible( true );
		m_pTripletBorder[2]->SetVisible( true );
		m_pTripletStatus[2]->SetVisible( true );
	}
	const int BufLen = 128;
	char buf[BufLen];
	int col = m_lastTripletActive ? 0 : 1;
	int triplet = std::max( 0, m_lastTripletActive - 1 );
	int numTriplets = ( m_lastTripletActive != 0 && m_lastTripletActive != m_numTriplets - 1 ) ? 3 : 2;
	if ( m_numTriplets == 1 )
	{
		int i;
		col = 1;
		numTriplets = 1;

		for ( i = 0; i < 3; ++i )
			m_pMapButton[0][i]->SetVisible( false );
		m_pTripletBorder[0]->SetVisible( false );
		m_pTripletStatus[0]->SetVisible( false );
		for ( i = 0; i < 3; ++i )
			m_pMapButton[2][i]->SetVisible( false );
		m_pTripletBorder[2]->SetVisible( false );
		m_pTripletStatus[2]->SetVisible( false );
	}
	for ( int x = col; x < col + numTriplets; ++x, ++triplet )
	{
		MapVec maps = TheCareerGame->GetMaps()[triplet];
		int numDefeated = 0;
		bool tripletUnlocked = TheCareerGame->GetPlayableMap( maps[0]->GetName() ) != NULL;
		for ( int y = 0; y < 3; ++y )
		{
			CCareerMap *pMap = maps[y];
			m_pMapButton[x][y]->SetEnabled( true );
			snprintf( buf, BufLen, "#Career_Map_%s", pMap->GetName() );
			if ( !localize()->Find( buf ) )
				snprintf( buf, BufLen, "%s", pMap->GetName() );
			m_pMapButton[x][y]->SetText( buf );
			m_pMapButton[x][y]->SetTextInset( 8, 8 );
			m_pMapButton[x][y]->SetDefeated( pMap->IsDefeated() );
			if ( pMap->IsDefeated() )
				++numDefeated;
			snprintf( buf, BufLen, "gfx/thumbnails/maps/%s", pMap->GetName() );
			m_pMapButton[x][y]->SetTexture( buf );
			snprintf( buf, BufLen, "map %d %s", tripletUnlocked, pMap->GetName() );
			m_pMapButton[x][y]->SetCommand( buf );
			m_pMapButton[x][y]->SetTabPosition( 0 );
			m_pMapButton[x][y]->IgnoreDoubleClick();
			m_pMapButton[x][y]->SetMapName( pMap->GetName() );
			m_pMapButton[x][y]->SetActive( false );
		}
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		Color col;
		wchar_t wbuf[128];
		wchar_t intbuf[3] = L"\0";
		int nMission = std::min( triplet + 1, 100 );
		int iChar = 0;
		if ( nMission > 9 )
		{
			intbuf[iChar] = L'0' + nMission / 10;
			++iChar;
		}
		intbuf[iChar] = '0' + (unsigned int)( nMission % 10 );
		localize()->ConstructString( wbuf, sizeof( wbuf ), localize()->Find( "#Career_TripletNum" ), 1, intbuf );
		m_pTripletBorder[x]->SetText( wbuf );
		col = pScheme->GetColor( "TourOfDuty", col );
		m_pTripletBorder[x]->SetFgColor( col );
		if ( numDefeated < 3 && tripletUnlocked )
		{
			m_pTripletStatus[x]->SetText( "#Career_Current" );
			col = pScheme->GetColor( "CurrentTriplet", col );
		}
		else if ( tripletUnlocked )
		{
			m_pTripletStatus[x]->SetText( "#Career_Unlocked" );
			col = pScheme->GetColor( "UnlockedTriplet", col );
		}
		else
		{
			m_pTripletStatus[x]->SetText( "#Career_Locked" );
			col = pScheme->GetColor( "LockedTriplet", col );
		}
		m_pTripletStatus[x]->SetFgColor( col );
	}
	m_pMapButton[1][m_activeMapOffset]->SetActive( true );
}

void CCareerMapFrame::OnThink()
{
	CCareerBaseFrame::OnThink();
	if ( m_doPostActivate )
	{
		m_doPostActivate = false;
		m_lastTripletActive = -1;
		OnSliderMoved( m_pMapScroll->GetValue() );
	}
	if ( !m_numTriplets || !TheCareerGame->AreChecksumsOk() )
	{
		OnCommand( "Close" );
		MessageBox *box = new MessageBox( "Cannot start game", "WARNING: Game data is corrupt or missing.", NULL );
		box->DoModal( NULL );
	}
}

void CCareerMapFrame::Activate()
{
	m_numTriplets = TheCareerGame->GetMaps().size();
	m_pMapScroll->SetRange( 0, m_numTriplets );
	SetPos( 0, 0 );
	CCareerBaseFrame::Activate();
	GetNextButton()->RequestFocus( 0 );
	m_lastTripletActive = -1;
	const char *lastMap = TheCareerGame->GetLastMap();
	int tripletNum = TheCareerGame->GetMapTripletNum( lastMap );
	lastMap = TheCareerGame->GetLastMap();
	int tripletOffset = TheCareerGame->GetMapTripletOffset( lastMap );
	m_pMapScroll->SetValue( tripletNum );
	OnSliderMoved( tripletNum );
	if ( tripletOffset < 0 )
		tripletOffset = 0;
	m_activeMapOffset = tripletOffset;
	m_doPostActivate = true;
	for ( int i = 0; i < NUM_TRIPLETS; ++i )
		for ( int j = 0; j < 3; ++j )
			if ( m_pMapButton[i][j] )
				m_pMapButton[i][j]->SetActive( false );
	m_pMapButton[1][m_activeMapOffset]->SetActive( true );
	const int BufLen = 64;
	char buf[BufLen];
	for ( int i = 0; i < 4; ++i )
	{
		snprintf( buf, BufLen, "gfx/career/medals/Medal.0%d_%s", i + 1, TheCareerGame->IsMedalEarned( (CareerDifficultyType)i ) ? "Active" : "Inactive" );
		m_pMedalImage[i]->setTexture( buf, true );
		m_pMedalImage[i]->SetVisible( true );
		m_pMedalImage[i]->MoveToFront();
	}
}

Button *CCareerMapFrame::GetNextButton()
{
	if ( m_pNextButton && m_pNextButton->IsVisible() )
		return m_pNextButton;
	return m_pPlayButton;
}

void CCareerMapFrame::ShowMapDescription( CCareerMap *pMap )
{
	if ( !pMap )
	{
		m_pMapDesc->SetText( L"" );
		return;
	}
	if ( pMap->AreTeammatesAllowed() )
	{
		m_pNextButton->SetVisible( true );
		m_pPlayButton->SetVisible( false );
	}
	else
	{
		m_pNextButton->SetVisible( false );
		m_pPlayButton->SetVisible( true );
	}
	const int BufLen = 128;
	char buf[BufLen];
	snprintf( buf, BufLen, "#Career_Map_%s_CAPS", pMap->GetName() );
	if ( !localize()->Find( buf ) )
		snprintf( buf, BufLen, "%s", pMap->GetName() );
	m_pMapName->SetText( buf );
	snprintf( buf, BufLen, "gfx/thumbnails/maps_wide/%s", pMap->GetName() );
	m_pMapImage->setTexture( buf, true );
	ShowCareerMapDescription( m_pMapDesc, pMap, m_mapDescriptionColor, m_friendlyFireColor );
}

void CCareerMapFrame::OnCommand( const char *command )
{
	const char *remainder;
	if ( !SharedTokenWaiting( command ) )
		return;
	remainder = SharedParse( command );
	const char *cmd = SharedGetToken();
	if ( !stricmp( command, "close" ) )
	{
		OnClose();
		engine->pfnResetTutorMessageDecayData();
		g_pTaskbar->OnOpenNewCareerNameDialog();
	}
	else if ( !strcmp( cmd, "map" ) )
	{
		remainder = SharedParse( remainder );
		const char *enabledStr = SharedGetToken();
		remainder = SharedParse( remainder );
		const char *mapStr = SharedGetToken();
		if ( !enabledStr || !mapStr )
			return;
		int triplet = TheCareerGame->GetMapTripletNum( mapStr );
		if ( triplet < 0 )
			return;
		m_pMapScroll->SetValue( triplet );
		for ( int i = 0; i < NUM_TRIPLETS; ++i )
			for ( int j = 0; j < 3; ++j )
				if ( m_pMapButton[i][j] )
					m_pMapButton[i][j]->SetActive( false );
		int offset = TheCareerGame->GetMapTripletOffset( mapStr );
		m_activeMapOffset = std::max( 0, offset );
		m_pMapButton[1][m_activeMapOffset]->SetActive( true );
		GetNextButton()->RequestFocus( 0 );
	}
	else if ( !strcmp( command, "next" ) )
	{
		Career_Printf( "Going to team page using map [%s]\n", TheCareerGame->GetLastMap() );
		OnClose();
		if ( TheCareerGame->GetLastMapPtr()->AreTeammatesAllowed() )
			g_pTaskbar->OnOpenCareerBotDialog();
		else
			TheCareerGame->SendMatchCommand();
	}
	else
		Career_Printf( "Unknown command [%s] with map %s selected\n", command, TheCareerGame->GetLastMap() );
	Frame::OnCommand( command );
}

void CCareerMapFrame::ChangeActiveMap( int right, int down )
{
	int triplet = m_pMapScroll->GetValue();
	m_pMapScroll->SetValue( triplet + right );
	for ( int i = 0; i < NUM_TRIPLETS; ++i )
		for ( int j = 0; j < 3; ++j )
			if ( m_pMapButton[i][j] )
				m_pMapButton[i][j]->SetActive( false );
	m_activeMapOffset = std::max( 0, std::min( m_activeMapOffset + down, 2 ) );
	m_pMapButton[1][m_activeMapOffset]->SetActive( true );
	GetNextButton()->RequestFocus( 0 );
}

void CCareerMapFrame::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE ) OnCommand( "close" );
	else if ( code == KEY_ENTER ) Frame::OnKeyCodeTyped( KEY_SPACE );
	else if ( code == KEY_RIGHT ) ChangeActiveMap( 1, 0 );
	else if ( code == KEY_LEFT ) ChangeActiveMap( -1, 0 );
	else if ( code == KEY_UP ) ChangeActiveMap( 0, -1 );
	else if ( code == KEY_DOWN ) ChangeActiveMap( 0, 1 );
	else Frame::OnKeyCodeTyped( code );
}
