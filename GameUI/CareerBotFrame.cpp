#include "CareerBotFrame.h"
#include "../common/compiler.h"
#include "CareerGame.h"
#include "ImageButton.h"
#include "BitmapButton.h"
#include "Taskbar.h"
#include "DottedLabel.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/PanelHorizListPanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/IBorder.h"
#include "vgui/ILocalize.h"
#include "Random.h"
#include "bot/bot_profile.h"
#include <ctype.h>
#include <algorithm>
#include <stdio.h>
#include <string.h>

using namespace vgui2;

const int FillPaddingSel = 1;
const int ImagePadding = 3;
const int FillPadding = 3;

class CRect
{
protected:
	int m_x;
	int m_y;
	int m_w;
	int m_h;
public:
	CRect();
	CRect( int x, int y, int w, int h );
	int &x() { return m_x; }
	int &y() { return m_y; }
	int &w() { return m_w; }
	int &h() { return m_h; }
};

CRect::CRect()
{
	m_x = m_y = m_h = m_w = 0;
}

CRect::CRect( int x, int y, int w, int h ) : m_x( x ), m_y( y ), m_w( w ), m_h( h )
{
}

class CBotButton : public CImageButton
{
public:
	enum
	{
		ACTION_LEN = 8,
		IMAGE_CHAR = 0,
		IMAGE_WEAPON = 1,
		IMAGE_MAX = 2,
		TEXT_POINTS = 0,
		TEXT_NAME = 1,
		TEXT_SKILLLABEL = 2,
		TEXT_TEAMLABEL = 3,
		TEXT_AGGRESSIONLABEL = 4,
		TEXT_MAX_HEIGHT_CALC = 4,
		TEXT_SKILL = 5,
		TEXT_TEAM = 6,
		TEXT_AGGRESSION = 7,
		TEXT_MAX = 8,
	};
protected:
	Panel *m_pParent;
	const CCareerCharacter *m_char;
	Color m_normalColor;
	Color m_armedColor;
	Color m_depressedColor;
	Color m_disabledColor;
	Color m_bgColor;
	Color m_disabledBgColor;
	Color m_disabledTextColor;
	char m_action[ACTION_LEN];
	IBorder *m_armedBorder;
	TextImage *m_pText[TEXT_MAX];
	CRect m_textRect[TEXT_MAX];
	bool m_bImgUploaded[IMAGE_MAX];
	int m_nImgTextureId[IMAGE_MAX];
	char m_szImgTexture[IMAGE_MAX][128];
	CRect m_imgRect[IMAGE_MAX];
	bool m_showLock;
	struct bimage_t
	{
		int imageID;
		int width;
		int height;
	};
	bimage_t m_LockImageID;
public:
	CBotButton( Panel *parent, const char *panelName, const char *text );
	virtual ~CBotButton();
	void SetCharacter( const CCareerCharacter *pChar );
	const CCareerCharacter *GetCharacter();
	void SetAction( const char *action );
	bool HasCharacter( const char *name );
	virtual Color GetImageColor();
	virtual void PaintBackground();
	virtual void SetImgTexture( int num, const char *filename );
	virtual void ForceReload();
	virtual void PerformLayout();
	virtual void Paint();
	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual Color GetBgColor();
	void UpdateBgColor();
	void SetCategoryText( TextImage *pLabel, TextImage *pLevel, const char *category, float value );
	Color GetLevelColor( int level );
	HFont GetLevelFont( int level, IScheme *pScheme );
	void SetArmedBorder( IBorder *border );
	void ShowLock( bool state ) { m_showLock = state; }
protected:
	virtual IBorder *GetBorder( bool depressed, bool armed, bool selected, bool keyfocus );
	virtual void ForceImgUpload( int num );
	virtual void ForceImgReload( int num );
};

CBotButton::CBotButton( Panel *parent, const char *panelName, const char *text ) : CImageButton( parent, panelName, text )
{
	m_pParent = parent;
	SetSize( 75, 150 );
	m_char = NULL;
	m_action[0] = 0;
	m_showLock = false;
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	m_disabledColor = GetSchemeColor( "BotDisabledBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_armedColor = GetSchemeColor( "BotArmedBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_depressedColor = GetSchemeColor( "BotDepressedBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	m_normalColor = GetSchemeColor( "BotNormalBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	for ( int i = 0; i < IMAGE_MAX; ++i )
	{
		m_bImgUploaded[i] = false;
		m_nImgTextureId[i] = -1;
		m_szImgTexture[i][0] = 0;
	}
	for ( int i = 0; i < TEXT_MAX; ++i )
		m_pText[i] = new TextImage( "" );
	m_armedBorder = NULL;
	m_LockImageID.imageID = surface()->CreateNewTextureID( false );
	surface()->DrawSetTextureFile( m_LockImageID.imageID, "gfx/career/Lock", 0, false );
	surface()->DrawGetTextureSize( m_LockImageID.imageID, m_LockImageID.width, m_LockImageID.height );
	m_LockImageID.width = GetProportionalScaledValue( m_LockImageID.width );
	m_LockImageID.height = GetProportionalScaledValue( m_LockImageID.height );
}

CBotButton::~CBotButton()
{
	for ( int i = 0; i < TEXT_MAX; ++i )
		delete m_pText[i];
}

void CBotButton::SetArmedBorder( IBorder *border )
{
	m_armedBorder = border;
	InvalidateLayout( false, false );
}

IBorder *CBotButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	if ( !depressed && armed && IsEnabled() )
		return m_armedBorder;
	return Button::GetBorder( depressed, armed, selected, keyfocus );
}

void CBotButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetArmedSound( "sound/UI/buttonrollover.wav" );
	SetDepressedSound( "sound/UI/buttonclick.wav" );
	SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	char bgStr[16];
	if ( m_char )
		sprintf( bgStr, "BotBg%d", m_char->GetPoints() );
	else
		strcpy( bgStr, "BotBg0" );
	m_bgColor = pScheme->GetColor( bgStr, Color( 0, 0, 0, 0 ) );
	m_disabledBgColor = pScheme->GetColor( "BotBgDisabled", Color( 0, 0, 0, 0 ) );
	m_disabledTextColor = pScheme->GetColor( "BotTextDisabled", Color( 0, 0, 0, 0 ) );
	SetDefaultBorder( pScheme->GetBorder( "CareerButtonBorder" ) );
	SetDepressedBorder( pScheme->GetBorder( "CareerButtonDepressedBorder" ) );
	m_armedBorder = pScheme->GetBorder( "CareerButtonArmedBorder" );
}

void CBotButton::UpdateBgColor()
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	char bgStr[16];
	if ( m_char )
		sprintf( bgStr, "BotBg%d", m_char->GetPoints() );
	else
		strcpy( bgStr, "BotBg0" );
	m_bgColor = pScheme->GetColor( bgStr, Color( 0, 0, 0, 0 ) );
}

Color CBotButton::GetBgColor()
{
	if ( !IsEnabled() )
		return m_disabledBgColor;
	return m_bgColor;
}

Color CBotButton::GetImageColor()
{
	if ( !IsEnabled() )
		return m_disabledColor;
	if ( IsDepressed() )
		return m_depressedColor;
	if ( IsArmed() )
		return m_armedColor;
	return m_normalColor;
}

void CBotButton::SetAction( const char *action )
{
	strncpy( m_action, action, ACTION_LEN );
	m_action[ACTION_LEN - 1] = 0;
}

void CBotButton::SetCategoryText( TextImage *imgLabel, TextImage *imgValue, const char *category, float val )
{
	const int BufSize = 128;
	char catBuf[BufSize];
	char levelBuf[BufSize];
	int level = m_char->GetRange( val );
	snprintf( catBuf, sizeof( catBuf ), "#Career_%sDesc", category );
	snprintf( levelBuf, sizeof( levelBuf ), "#Career_LevelDesc%d", level );
	Color color = GetLevelColor( level );
	imgLabel->SetText( localize()->Find( catBuf ) );
	imgValue->SetText( localize()->Find( levelBuf ) );
	imgValue->SetColor( color );
}

Color CBotButton::GetLevelColor( int level )
{
	char levelBuf[128];
	snprintf( levelBuf, sizeof( levelBuf ), "BotRange%d", level );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	return GetSchemeColor( levelBuf, GetSchemeColor( "ControlBG", pScheme ), pScheme );
}

HFont CBotButton::GetLevelFont( int level, IScheme *pScheme )
{
	char levelBuf[128];
	snprintf( levelBuf, sizeof( levelBuf ), "BotRange%dFont", level );
	return pScheme->GetFontEx( pScheme->GetResourceString( levelBuf ), IsProportional(), IsHDProportional() );
}

const char *GetPreferredWeapon( const BotProfile *pProfile )
{
	const char *terroristWeapons[] = { "galil", "ak47", "sg552", "g3sg1", "mac10", "elites", NULL };
	const char *counterTerroristWeapons[] = { "shield", "famas", "m4a1", "aug", "sg550", "tmp", "fn57", NULL };
	const char **disallowedWeapons = !TheCareerGame->PlayAsCT() ? counterTerroristWeapons : terroristWeapons;
	const char *weapon = NULL;
	for ( int i = 0; i < pProfile->GetWeaponPreferenceCount(); ++i )
	{
		weapon = pProfile->GetWeaponPreferenceAsString( i );
		int j = 0;
		const char *disallowed = disallowedWeapons[j];
		while ( weapon && disallowed && *disallowed )
		{
			if ( !strcmp( weapon, disallowed ) )
			{
				weapon = NULL;
				break;
			}
			disallowed = disallowedWeapons[++j];
		}
		if ( weapon )
			break;
	}
	return weapon;
}

void CBotButton::SetCharacter( const CCareerCharacter *c )
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( !GetFont() )
	{
		if ( pScheme )
			SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	}
	m_char = c;
	if ( !c )
	{
		SetCommand( "EmptyChar" );
		SetText( "" );
		for ( int i = 0; i < TEXT_MAX; ++i )
		{
			m_pText[i]->SetText( "" );
			m_pText[i]->SetFont( GetFont() );
		}
		SetImgTexture( IMAGE_CHAR, "" );
		SetImgTexture( IMAGE_WEAPON, "" );
		InvalidateLayout( false, false );
		return;
	}
	const int BufLen = 128;
	char buf[BufLen];
	SetImgTexture( IMAGE_CHAR, "" );
	SetImgTexture( IMAGE_WEAPON, "" );
	snprintf( buf, sizeof( buf ), "%s %s", m_action, m_char->GetName() );
	SetCommand( buf );
	SetText( "" );
	const BotProfile *pProfile = m_char->GetProfile();
	int i;
	for ( i = 0; i < TEXT_MAX; ++i )
	{
		m_pText[i]->SetFont( GetFont() );
		m_pText[i]->SetDrawWidth( GetWide() - 4 );
		m_pText[i]->SetColor( Color( 255, 255, 255, 255 ) );
	}
	wchar_t wInt[2] = L"0";
	wchar_t wbuf[BufLen];
	wInt[0] = m_char->GetPoints() % 10 + L'0';
	localize()->ConstructString( wbuf, sizeof( wbuf ), localize()->Find( "#Career_Cost" ), 1, wInt );
	m_pText[TEXT_POINTS]->SetText( wbuf );
	m_pText[TEXT_POINTS]->SetColor( GetSchemeColor( "BotPoints", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pText[TEXT_POINTS]->SetFont( pScheme->GetFontEx( pScheme->GetResourceString( "BotPointsFont" ), IsProportional(), IsHDProportional() ) );
	strcpy( buf, m_char->GetName() );
	for ( i = 0; i < strlen( buf ); ++i )
		buf[i] = toupper( buf[i] );
	m_pText[TEXT_NAME]->SetText( buf );
	m_pText[TEXT_NAME]->SetColor( GetSchemeColor( "BotName", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pText[TEXT_NAME]->SetFont( pScheme->GetFontEx( pScheme->GetResourceString( "BotNameFont" ), IsProportional(), IsHDProportional() ) );
	SetCategoryText( m_pText[TEXT_SKILLLABEL], m_pText[TEXT_SKILL], "Skill", pProfile->GetSkill() );
	m_pText[TEXT_SKILLLABEL]->SetColor( GetSchemeColor( "BotDesc", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pText[TEXT_SKILL]->SetFont( GetLevelFont( m_char->GetRange( pProfile->GetSkill() ), pScheme ) );
	m_pText[TEXT_SKILLLABEL]->SetFont( pScheme->GetFontEx( pScheme->GetResourceString( "BotCategoryFont" ), IsProportional(), IsHDProportional() ) );
	SetCategoryText( m_pText[TEXT_TEAMLABEL], m_pText[TEXT_TEAM], "Team", pProfile->GetTeamwork() );
	m_pText[TEXT_TEAMLABEL]->SetColor( GetSchemeColor( "BotDesc", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pText[TEXT_TEAM]->SetFont( GetLevelFont( m_char->GetRange( pProfile->GetTeamwork() ), pScheme ) );
	m_pText[TEXT_TEAMLABEL]->SetFont( pScheme->GetFontEx( pScheme->GetResourceString( "BotCategoryFont" ), IsProportional(), IsHDProportional() ) );
	SetCategoryText( m_pText[TEXT_AGGRESSIONLABEL], m_pText[TEXT_AGGRESSION], "Aggression", pProfile->GetAggression() );
	m_pText[TEXT_AGGRESSIONLABEL]->SetColor( GetSchemeColor( "BotDesc", GetSchemeColor( "ControlBG", pScheme ), pScheme ) );
	m_pText[TEXT_AGGRESSION]->SetFont( GetLevelFont( m_char->GetRange( pProfile->GetAggression() ), pScheme ) );
	m_pText[TEXT_AGGRESSIONLABEL]->SetFont( pScheme->GetFontEx( pScheme->GetResourceString( "BotCategoryFont" ), IsProportional(), IsHDProportional() ) );
	const char *preferredWeapon = GetPreferredWeapon( pProfile );
	if ( preferredWeapon )
	{
		snprintf( buf, sizeof( buf ), "gfx/career/weapons/640_%s", preferredWeapon );
		SetImgTexture( IMAGE_WEAPON, buf );
	}
	else
		SetImgTexture( IMAGE_WEAPON, "" );
	const char *skinFilename = m_char->GetSkinThumbnailFname();
	if ( skinFilename )
		SetImgTexture( IMAGE_CHAR, skinFilename );
	InvalidateLayout( false, false );
}

bool CBotButton::HasCharacter( const char *name )
{
	if ( !name )
		return m_char != NULL;
	if ( !m_char )
		return false;
	return !strcmp( name, m_char->GetName() );
}

const CCareerCharacter *CBotButton::GetCharacter()
{
	return m_char;
}

void CBotButton::SetImgTexture( int num, const char *filename )
{
	if ( (unsigned int)num >= IMAGE_MAX )
		return;
	strcpy( m_szImgTexture[num], filename );
	if ( m_bImgUploaded[num] )
		ForceImgReload( num );
	else
		ForceImgUpload( num );
}

void CBotButton::ForceImgUpload( int num )
{
	if ( (unsigned int)num >= IMAGE_MAX || !m_szImgTexture[num][0] )
		return;
	m_bImgUploaded[num] = true;
	m_nImgTextureId[num] = surface()->CreateNewTextureID( false );
	surface()->DrawSetTextureFile( m_nImgTextureId[num], m_szImgTexture[num], 0, true );
}

void CBotButton::ForceImgReload( int num )
{
	if ( (unsigned int)num < IMAGE_MAX && m_bImgUploaded[num] )
		surface()->DrawSetTextureFile( m_nImgTextureId[num], m_szImgTexture[num], 0, true );
}

void CBotButton::ForceReload()
{
	CImageButton::ForceReload();
	for ( int i = 0; i < IMAGE_MAX; ++i )
		ForceImgReload( i );
}

void CBotButton::PaintBackground()
{
	CImageButton::PaintBackground();
	for ( int i = 0; i < IMAGE_MAX; ++i )
	{
		if ( !m_szImgTexture[i][0] )
			continue;
		if ( !m_bImgUploaded[i] )
			ForceImgUpload( i );
		Color col = GetImageColor();
		surface()->DrawSetColor( col );
		surface()->DrawSetTexture( m_nImgTextureId[i] );
		surface()->DrawTexturedRect( m_imgRect[i].x(), m_imgRect[i].y(), m_imgRect[i].x() + m_imgRect[i].w(), m_imgRect[i].y() + m_imgRect[i].h() );
		if ( i == IMAGE_CHAR )
		{
			if ( IsEnabled() )
				surface()->DrawSetColor( Color( 255, 255, 255, 255 ) );
			else
				surface()->DrawSetColor( m_disabledTextColor );
			surface()->DrawOutlinedRect( m_imgRect[i].x() - 1, m_imgRect[i].y() - 1, m_imgRect[i].x() + m_imgRect[i].w() + 1, m_imgRect[i].y() + m_imgRect[i].h() + 1 );
		}
	}
	if ( m_showLock )
	{
		int x, y, w, h;
		GetSize( w, h );
		x = w - ImagePadding - m_LockImageID.width;
		y = h - ImagePadding - m_LockImageID.height;
		w -= ImagePadding;
		h -= ImagePadding;
		surface()->DrawSetColor( 255, 255, 255, 255 );
		surface()->DrawSetTexture( m_LockImageID.imageID );
		surface()->DrawTexturedRect( x, y, w, h );
	}
}

void CBotButton::PerformLayout()
{
	Button::PerformLayout();
	int boxWidth, boxHeight;
	GetSize( boxWidth, boxHeight );
	const int groupSpacing = 5;
	const int itemSpacing = 1;
	int itemWidth, itemHeight;
	int i;
	int height = 24;
	for ( i = 0; i < TEXT_MAX; ++i )
	{
		m_pText[i]->ResizeImageToContent();
		m_pText[i]->GetContentSize( itemWidth, itemHeight );
		m_textRect[i].x() = std::max( 0, ( boxWidth - itemWidth ) / 2 );
		m_textRect[i].y() = height;
		m_textRect[i].w() = itemWidth;
		m_textRect[i].h() = itemHeight;
		if ( i <= TEXT_MAX_HEIGHT_CALC )
			height += itemHeight;
	}
	int imageHeight = boxHeight - height;
	if ( imageHeight < 10 )
	{
		m_imgRect[IMAGE_CHAR] = CRect();
		m_imgRect[IMAGE_WEAPON] = CRect();
	}
	else
	{
		int charHeight = 2 * imageHeight / 3;
		if ( charHeight >= boxWidth )
			charHeight = boxWidth;
		m_imgRect[IMAGE_CHAR] = CRect( std::max( 0, ( boxWidth - charHeight ) / 2 ), 0, charHeight, charHeight );
		int weaponHeight = imageHeight - charHeight;
		if ( m_szImgTexture[IMAGE_WEAPON][0] )
		{
			int texWidth = 0, texHeight = 0;
			surface()->DrawGetTextureSize( m_nImgTextureId[IMAGE_WEAPON], texWidth, texHeight );
			if ( texHeight && texWidth )
			{
				float ratio1 = (float)weaponHeight / texHeight;
				float ratio2 = (float)boxWidth / texWidth;
				float ratio = std::min( ratio1, ratio2 );
				m_imgRect[IMAGE_WEAPON] = CRect( std::max( 0, ( boxWidth - (int)( texWidth * ratio ) ) / 2 ), 0, (int)( texWidth * ratio ), (int)( texHeight * ratio ) );
			}
			else
				m_imgRect[IMAGE_WEAPON] = CRect();
		}
		else
			m_imgRect[IMAGE_WEAPON] = CRect();
	}
	m_textRect[TEXT_POINTS].y() = groupSpacing;
	height = m_textRect[TEXT_POINTS].h() + 2 * groupSpacing;
	if ( m_szImgTexture[IMAGE_CHAR][0] )
	{
		m_imgRect[IMAGE_CHAR].y() = height;
		height += m_imgRect[IMAGE_CHAR].h() + groupSpacing;
	}
	m_textRect[TEXT_NAME].y() = height;
	height += m_textRect[TEXT_NAME].h() + itemSpacing;
	int labelWidth, labelHeight;
	int textInset = GetProportionalScaledValue( 4 );
	m_pText[TEXT_SKILLLABEL]->GetContentSize( labelWidth, labelHeight );
	m_pText[TEXT_SKILL]->GetContentSize( itemWidth, itemHeight );
	m_textRect[TEXT_SKILLLABEL].y() = height;
	m_textRect[TEXT_SKILL].y() = height;
	m_textRect[TEXT_SKILLLABEL].x() = textInset;
	m_textRect[TEXT_SKILL].x() = boxWidth - m_textRect[TEXT_SKILL].w() - textInset;
	height += m_textRect[TEXT_SKILL].h() + itemSpacing;
	m_pText[TEXT_TEAMLABEL]->GetContentSize( labelWidth, labelHeight );
	m_pText[TEXT_TEAM]->GetContentSize( itemWidth, itemHeight );
	m_textRect[TEXT_TEAMLABEL].y() = height;
	m_textRect[TEXT_TEAM].y() = height;
	m_textRect[TEXT_TEAMLABEL].x() = textInset;
	m_textRect[TEXT_TEAM].x() = boxWidth - m_textRect[TEXT_TEAM].w() - textInset;
	height += m_textRect[TEXT_TEAM].h() + itemSpacing;
	m_pText[TEXT_AGGRESSIONLABEL]->GetContentSize( labelWidth, labelHeight );
	m_pText[TEXT_AGGRESSION]->GetContentSize( itemWidth, itemHeight );
	m_textRect[TEXT_AGGRESSIONLABEL].y() = height;
	m_textRect[TEXT_AGGRESSION].y() = height;
	m_textRect[TEXT_AGGRESSIONLABEL].x() = textInset;
	m_textRect[TEXT_AGGRESSION].x() = boxWidth - m_textRect[TEXT_AGGRESSION].w() - textInset;
	if ( m_szImgTexture[IMAGE_WEAPON][0] )
		m_imgRect[IMAGE_WEAPON].y() = height + itemSpacing + m_textRect[TEXT_SKILL].h();
}

void CBotButton::Paint()
{
	Button::Paint();
	for ( int i = 0; i < TEXT_MAX; ++i )
	{
		m_pText[i]->SetPos( m_textRect[i].x(), m_textRect[i].y() );
		if ( IsEnabled() )
			m_pText[i]->Paint();
		else
		{
			Color color = m_pText[i]->GetColor();
			m_pText[i]->SetColor( m_disabledTextColor );
			m_pText[i]->Paint();
			m_pText[i]->SetColor( color );
		}
	}
}

CCareerBotFrame::CCareerBotFrame( Panel *parent ) : CCareerBaseFrame( parent, "CareerBotFrame", false )
{
	SetTitle( "#Career_Bot_Frame", true );
	m_pPoolBackground = new CDottedBgLabel( this, "PoolBackground", "", 0, 0, 0 );
	m_pPoolBackground->SetTextInset( 2, 2 );
	m_pHiredBackground = new CDottedBgLabel( this, "HiredBackground", "", 0, 0, 0 );
	m_pHiredBackground->SetTextInset( 2, 2 );
	new vgui2::CBitmapImagePanel( this, "TitlePanel", "gfx/career/Logo_CSCZ_Big" );
	new vgui2::CBitmapImagePanel( this, "AssembleTeamPanel", "gfx/career/hed_assembleteam" );
	new vgui2::CBitmapImagePanel( this, "CareerPointsPanel", "resource/career_points" );
	m_pPointsLabel = new Label( this, "LabelPoints", "" );
	m_pListPanel = new PanelHorizListPanel( this, "PanelListPanel" );
	int i;
	int x = 555;
	int y = 75;
	for ( i = MAX_HIRED - 1; i >= 0; --i )
	{
		char buf[64];
		sprintf( buf, "HireButton%d", i );
		m_pHiredButton[i] = new CBotButton( this, buf, buf );
		m_pHiredButton[i]->SetCommand( buf );
		m_pHiredButton[i]->SetPos( x, y );
		m_pHiredButton[i]->SetAction( "fire" );
		x -= m_pHiredButton[i]->GetWide() + 5;
	}
	m_pAutoRosterButton = new CBitmapButton( this, "ButtonAutoRoster", "", "gfx/career/circled_lightningbolt_away_big", "gfx/career/circled_lightningbolt_over_big", "gfx/career/circled_lightningbolt_clicked_big", NULL );
	m_buttons.PutElement( m_pAutoRosterButton );
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	bool hiresImages = true;
	m_pJumpButtons.AddToTail( NULL );
	for ( i = 1; i <= 5; ++i )
	{
		char buf[5][64];
		sprintf( buf[0], "ButtonJump%d", i );
		sprintf( buf[1], "gfx/career/circled_%d_away%s", i, hiresImages ? "_big" : "" );
		sprintf( buf[2], "gfx/career/circled_%d_over%s", i, hiresImages ? "_big" : "" );
		sprintf( buf[3], "gfx/career/circled_%d_clicked%s", i, hiresImages ? "_big" : "" );
		sprintf( buf[4], "gfx/career/circled_%d_disabled%s", i, hiresImages ? "_big" : "" );
		m_pJumpButtons.AddToTail( new CBitmapButton( this, buf[0], "", buf[1], buf[2], buf[3], buf[4] ) );
		m_buttons.PutElement( m_pJumpButtons[i] );
	}
	m_pStartButton = new CCareerButton( this, "ButtonPlay", "#Career_Start", "gfx/career/icon_forward", true );
	m_buttons.PutElement( m_pStartButton );
	m_pPrevButton = new CCareerButton( this, "ButtonPrev", "#Career_BotPrev", "gfx/career/icon_backward", false );
	m_buttons.PutElement( m_pPrevButton );
	m_pPoolPgUpButton = new CBitmapButton( this, "ButtonBotPageUp", "", "gfx/career/LeftArrow_away", "gfx/career/LeftArrow_over", "gfx/career/LeftArrow_clicked", NULL );
	m_buttons.PutElement( m_pPoolPgUpButton );
	m_pPoolPgDownButton = new CBitmapButton( this, "ButtonBotPageDown", "", "gfx/career/RightArrow_away", "gfx/career/RightArrow_over", "gfx/career/RightArrow_clicked", NULL );
	m_buttons.PutElement( m_pPoolPgDownButton );
	m_pPointsLeftLabel = new Label( this, "LabelPointsLeft", "" );
	LoadControlSettings( "Resource/CareerBotFrame.res", NULL );
	for ( i = MAX_HIRED - 1; i >= 0; --i )
		m_pHiredButton[i]->SetCharacter( NULL );
}

CCareerBotFrame::~CCareerBotFrame()
{
}

void CCareerBotFrame::ApplySchemeSettings( IScheme *pScheme )
{
	CCareerBaseFrame::ApplySchemeSettings( pScheme );
	m_pPointsLabel->SetFgColor( pScheme->GetColor( "WindowBG", Color( 0, 0, 0, 0 ) ) );
	m_pListPanel->SetBorder( NULL );
	Color col( 0, 0, 0, 0 );
	col = pScheme->GetColor( "ControlDarkBG", col );
	m_pPoolBackground->SetBgColor( col );
	m_pHiredBackground->SetBgColor( col );
	m_pPoolPgUpButton->SetBgColor( Color( 255, 255, 255, 255 ) );
	m_pPoolPgDownButton->SetBgColor( Color( 255, 255, 255, 255 ) );
	m_pPointsLeftLabel->SetFgColor( pScheme->GetColor( "PlayerName", Color( 0, 0, 0, 0 ) ) );
}

void CCareerBotFrame::OnThink()
{
	CCareerBaseFrame::OnThink();
	if ( !m_initialLayoutDone )
	{
		int low, high;
		m_pListPanel->GetSliderRange( low, high );
		if ( low || high )
		{
			m_initialLayoutDone = true;
			int position = TheCareerGame->GetBotPoolSliderPosition();
			m_pListPanel->SetSliderPosition( position );
			m_pListPanel->InvalidateLayout( false, false );
		}
	}
}

template <class T>
void CUtlVectorSort( CUtlVector<T> &vec, int ( *compareFunc )( const void *, const void * ) )
{
	if ( vec.Count() )
	{
		T *elements = &vec[0];
		qsort( elements, vec.Count(), sizeof( T ), compareFunc );
	}
}

int BotSortFunc( const void *p1, const void *p2 )
{
	typedef const CCareerCharacter *BotPtr;
	if ( !p1 || !p2 || !*(BotPtr *)p1 || !*(BotPtr *)p2 )
		return 0;
	bool less = **(BotPtr *)p1 < **(BotPtr *)p2;
	bool greater = **(BotPtr *)p2 < **(BotPtr *)p1;
	return less ? -1 : greater;
}

void CCareerBotFrame::Activate()
{
	SetPos( 0, 0 );
	CCareerBaseFrame::Activate();
	int w, h;
	int i;
	m_pHiredButton[0]->GetSize( w, h );
	m_pListPanel->DeleteAllItems();
	CharacterVec allChars = TheCareerGame->GetAvailableCharacters();
	CharacterVec hiredChars = TheCareerGame->GetHiredCharacters();
	while ( !hiredChars.empty() )
	{
		allChars.push_back( hiredChars.back() );
		hiredChars.pop_back();
	}
	CUtlVector<CCareerCharacter *> sortedCharacters;
	for ( i = 0; i < allChars.size(); ++i )
		sortedCharacters.AddToTail( allChars[i] );
	CUtlVectorSort( sortedCharacters, BotSortFunc );
	CharacterVecIt it;
	for ( i = 0; i < sortedCharacters.Count(); ++i )
	{
		const CCareerCharacter *c = sortedCharacters[i];
		char buf[64];
		sprintf( buf, "PoolButton%s", c->GetName() );
		CBotButton *pButton = new CBotButton( this, buf, buf );
		pButton->SetCommand( buf );
		pButton->SetSize( w, h );
		pButton->SetAction( "hire" );
		pButton->SetCharacter( c );
		m_pListPanel->AddItem( pButton );
	}
	m_initialLayoutDone = false;
	for ( i = 0; i < MAX_HIRED; ++i )
		m_pHiredButton[i]->SetCharacter( NULL );
	int poolSize = m_pListPanel->GetItemCount();
	CBotButton *pPoolButton;
	for ( i = 0; i < poolSize; ++i )
	{
		pPoolButton = (CBotButton *)m_pListPanel->GetItem( i );
		if ( pPoolButton )
			pPoolButton->SetVisible( true );
	}
	hiredChars = TheCareerGame->GetHiredCharacters();
	for ( it = hiredChars.begin(); it != hiredChars.end(); ++it )
	{
		CCareerCharacter *c = *it;
		CBotButton *pHiredButton = GetHiredButton( NULL );
		CBotButton *pPoolButton = GetPoolButton( c->GetName() );
		if ( pHiredButton && pPoolButton )
		{
			pPoolButton->SetVisible( false );
			pHiredButton->SetCharacter( pPoolButton->GetCharacter() );
		}
	}
	SortHires();
	UpdatePointsRemaining();
	m_pListPanel->SetSliderPosition( TheCareerGame->GetBotPoolSliderPosition() );
	m_pListPanel->InvalidateLayout( false, false );
	int highestFlashed = TheCareerGame->GetHighestCostAvailable( TheCareerGame->GetPointsFlashed() );
	int currentHighest = TheCareerGame->GetHighestCostAvailable( -1 );
	for ( i = 1; i <= currentHighest && i < m_pJumpButtons.Count(); ++i )
	{
		m_pJumpButtons[i]->SetEnabled( true );
		if ( highestFlashed < currentHighest )
			m_pJumpButtons[i]->Flash();
	}
	for ( i = currentHighest + 1; i < m_pJumpButtons.Count(); ++i )
		m_pJumpButtons[i]->SetEnabled( false );
	TheCareerGame->MarkJumpButtonsFlashed();
	m_pStartButton->RequestFocus( 0 );
}

CBotButton *CCareerBotFrame::GetHiredButton( const char *name )
{
	int i;
	for ( i = 0; i < MAX_HIRED; ++i )
	{
		if ( !name && !m_pHiredButton[i]->HasCharacter( name ) )
			return m_pHiredButton[i];
		if ( name && m_pHiredButton[i]->HasCharacter( name ) )
			return m_pHiredButton[i];
	}
	return NULL;
}

CBotButton *CCareerBotFrame::GetPoolButton( const char *name )
{
	if ( !name )
		return NULL;
	int i;
	CBotButton *pPoolButton;
	int poolSize = m_pListPanel->GetItemCount();
	for ( i = 0; i < poolSize; ++i )
	{
		pPoolButton = (CBotButton *)m_pListPanel->GetItem( i );
		if ( pPoolButton )
		{
			if ( pPoolButton->HasCharacter( name ) )
				return pPoolButton;
		}
	}
	return NULL;
}

void CCareerBotFrame::UpdatePointsRemaining()
{
	char tmp[16];
	sprintf( tmp, "%d", TheCareerGame->GetPointsRemaining() );
	m_pPointsLabel->SetText( tmp );
	int i;
	bool openHiredSpot = false;
	for ( i = 0; i < MAX_HIRED; ++i )
	{
		m_pHiredButton[i]->UpdateBgColor();
		if ( m_pHiredButton[i]->HasCharacter( NULL ) )
			m_pHiredButton[i]->SetEnabled( true );
		else
		{
			openHiredSpot = true;
			m_pHiredButton[i]->SetEnabled( false );
		}
	}
	CBotButton *pPoolButton;
	int poolSize = m_pListPanel->GetItemCount();
	int maxPoints = TheCareerGame->GetHighestCostAvailable( -1 );
	for ( i = 0; i < poolSize; ++i )
	{
		pPoolButton = (CBotButton *)m_pListPanel->GetItem( i );
		if ( !pPoolButton )
			continue;
		const CCareerCharacter *pChar = pPoolButton->GetCharacter();
		if ( pChar && pChar->GetPoints() <= maxPoints )
		{
			pPoolButton->SetEnabled( openHiredSpot && pChar->GetPoints() <= TheCareerGame->GetPointsRemaining() );
			pPoolButton->ShowLock( false );
		}
		else
		{
			pPoolButton->SetEnabled( false );
			pPoolButton->ShowLock( true );
		}
	}
}

void CCareerBotFrame::OnCommand( const char *command )
{
	if ( !strcmp( command, "close" ) )
		OnClose();
	else if ( !strcmp( command, "prev" ) )
	{
		Career_Printf( "Going to map page\n" );
		OnClose();
		g_pTaskbar->OnOpenCareerMapDialog( false );
	}
	else if ( !strcmp( command, "EmptyChar" ) )
	{
	}
	else if ( !strcmp( command, "AutoRoster" ) )
	{
		AutoRoster();
		m_pStartButton->RequestFocus( 0 );
	}
	else if ( !strncmp( command, "hire ", 5 ) && strlen( command ) > 5 )
	{
		Hire( command + 5 );
		m_pStartButton->RequestFocus( 0 );
	}
	else if ( !strncmp( command, "fire ", 5 ) && strlen( command ) > 5 )
	{
		Fire( command + 5 );
		m_pStartButton->RequestFocus( 0 );
	}
	else if ( !strcmp( command, "start" ) )
	{
		int position = m_pListPanel->GetSliderPosition();
		TheCareerGame->SetBotPoolSliderPosition( position );
		TheCareerGame->SendMatchCommand();
		OnClose();
	}
	else if ( !strcmp( command, "PoolPageUp" ) )
	{
		int position = m_pListPanel->GetSliderPosition();
		int window = m_pListPanel->GetScrollBar()->GetRangeWindow();
		m_pListPanel->SetSliderPosition( position - window );
		m_pStartButton->RequestFocus( 0 );
	}
	else if ( !strcmp( command, "PoolPageDown" ) )
	{
		int position = m_pListPanel->GetSliderPosition();
		int window = m_pListPanel->GetScrollBar()->GetRangeWindow();
		m_pListPanel->SetSliderPosition( position + window );
		m_pStartButton->RequestFocus( 0 );
	}
	else if ( !strncmp( command, "jump ", 5 ) && strlen( command ) == 6 )
	{
		int jumpToPoints = command[5] - '0';
		if ( jumpToPoints < 1 || jumpToPoints > 5 )
			return;
		int i = 0;
		CBotButton *pPoolButton;
		int poolSize = m_pListPanel->GetItemCount();
		for ( ; i < poolSize; ++i )
		{
			pPoolButton = (CBotButton *)m_pListPanel->GetItem( i );
			if ( !pPoolButton || !pPoolButton->GetCharacter() ) continue;
			if ( pPoolButton->GetCharacter()->GetPoints() == jumpToPoints && pPoolButton->IsVisible() )
			{
				int x, y;
				pPoolButton->GetPos( x, y );
				Career_Printf( "Jump to %d found someone in index %d at %d, %d\n", jumpToPoints, i, x, y );
				m_pListPanel->SetSliderPosition( x );
				m_pStartButton->RequestFocus( 0 );
				return;
			}
		}
		m_pStartButton->RequestFocus( 0 );
	}
	else
		Career_Printf( "Unknown command [%s]\n", command );
	Frame::OnCommand( command );
}

int CCareerBotFrame::Hire( const char *name )
{
	CBotButton *pHiredButton = GetHiredButton( NULL );
	CBotButton *pPoolButton = GetPoolButton( name );
	if ( pHiredButton && pPoolButton )
	{
		if ( TheCareerGame->Hire( name ) )
		{
			pPoolButton->SetVisible( false );
			pHiredButton->SetCharacter( pPoolButton->GetCharacter() );
			UpdatePointsRemaining();
			SortHires();
			m_pListPanel->InvalidateLayout( false, false );
			pHiredButton->InvalidateLayout( false, false );
			return pPoolButton->GetCharacter()->GetPoints();
		}
	}
	return 0;
}

void CCareerBotFrame::Fire( const char *name )
{
	if ( !name )
		return;
	CBotButton *pHiredButton = GetHiredButton( name );
	CBotButton *pPoolButton = GetPoolButton( name );
	if ( pHiredButton && pPoolButton )
	{
		if ( TheCareerGame->Fire( name ) )
		{
			pPoolButton->SetVisible( true );
			pHiredButton->SetCharacter( NULL );
			UpdatePointsRemaining();
			SortHires();
			m_pListPanel->InvalidateLayout( false, false );
		}
	}
}

void CCareerBotFrame::SortHires()
{
	std::vector<const CCareerCharacter *> hired;
	int i;
	for ( i = 0; i < MAX_HIRED; ++i )
	{
		if ( m_pHiredButton[i]->HasCharacter( NULL ) )
		{
			hired.push_back( m_pHiredButton[i]->GetCharacter() );
			m_pHiredButton[i]->SetCharacter( NULL );
		}
	}
	std::vector<const CCareerCharacter *>::iterator it;
	for ( it = hired.begin(), i = 0; it != hired.end(); ++it, ++i )
		m_pHiredButton[i]->SetCharacter( *it );
	UpdatePointsRemaining();
}

CUtlVector<const CCareerCharacter *> *CCareerBotFrame::GetPoolCharacters( int points )
{
	CUtlVector<const CCareerCharacter *> *chars = new CUtlVector<const CCareerCharacter *>;
	int i;
	CBotButton *pPoolButton;
	int poolSize = m_pListPanel->GetItemCount();
	for ( i = poolSize - 1; i >= 0; --i )
	{
		pPoolButton = (CBotButton *)m_pListPanel->GetItem( i );
		if ( !pPoolButton )
			continue;
		const CCareerCharacter *pChar = pPoolButton->GetCharacter();
		if ( pPoolButton->IsVisible() && pChar && pChar->GetPoints() == points )
			chars->AddToTail( pChar );
	}
	return chars;
}

void CCareerBotFrame::AutoRoster()
{
	int i;
	while ( m_pHiredButton[0]->GetCharacter() )
		Fire( m_pHiredButton[0]->GetCharacter()->GetName() );
	int numOpen = MAX_HIRED;
	for ( i = 0; i < MAX_HIRED; ++i )
	{
		if ( m_pHiredButton[i]->HasCharacter( NULL ) )
			--numOpen;
	}
	int pointsRemaining = TheCareerGame->GetPointsRemaining();
	int pointsPerSlot = pointsRemaining / numOpen;
	int remainder = pointsRemaining % numOpen;
	for ( i = 0; HLSDK_LIKELY( i < (unsigned char)numOpen ); ++i )
	{
		int points = pointsPerSlot;
		if ( remainder )
			++points;
		int j;
		bool done = false;
		for ( j = points; j > 0 && !done; --j )
		{
			CUtlVector<const CCareerCharacter *> *chars = GetPoolCharacters( j );
			while ( !done && chars->Count() )
			{
				int testIndex = RandomLong( 0, chars->Count() - 1 );
				const CCareerCharacter *pChar = (*chars)[testIndex];
				chars->FastRemove( testIndex );
				if ( Hire( pChar->GetName() ) != 0 )
				{
					if ( j == points && remainder )
						--remainder;
					done = true;
				}
			}
			delete chars;
		}
	}
}

void CCareerBotFrame::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
		OnCommand( "prev" );
	if ( code == KEY_ENTER )
	{
		OnCommand( "start" );
		return;
	}
	Frame::OnKeyCodeTyped( code );
}
