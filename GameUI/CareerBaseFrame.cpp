#include "CareerGame.h"
#include "../common/compiler.h"
#include "CareerBaseFrame.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/IScheme.h"
#include "vgui/IImage.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/BitmapImagePanel.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/BuildGroup.h"
#include "vgui/ILocalize.h"
#include "Taskbar.h"
#include "CareerDefinitions.h"
#include "EngineInterface.h"
#include <wchar.h>
#include "shared_util.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

using namespace vgui2;

const int FillPaddingSel = 1;
const int ImagePadding = 1;
const int FillPadding = 4;

void CCareerPanelListPanel::ApplySchemeSettings( IScheme *pScheme )
{
	CPanelListPanel::ApplySchemeSettings( pScheme );
	ScrollBar *vbar = GetScrollbar();
	vbar->SetBorder( pScheme->GetBorder( "BrowserBorder" ) );
}

ColorFade::ColorFade()
{
	m_startColor = m_endColor;
	m_fadePercent = 0.0f;
	m_direction = down;
}

void ColorFade::SetFade( Color startColor, Color endColor, float fadePercent, FadeDir direction )
{
	m_startColor = startColor;
	m_endColor = endColor;
	m_fadePercent = fadePercent;
	m_direction = direction;
}

void ColorFade::DrawFade( int x, int y, int w, int h )
{
	surface()->DrawSetColor( m_startColor );
	surface()->DrawFilledRect( x, y, x + w, y + h );
}

CCareerButton::CCareerButton( Panel *parent, const char *buttonName, const char *buttonText, const char *image, bool textFirst )
	: Button( parent, buttonName, "" )
{
	m_armedBorder = NULL;
	m_textImage = new TextImage( buttonText );
	m_image = scheme()->GetImage( image, true );
	m_textFirst = textFirst;
}

void CCareerButton::Paint()
{
	int buttonWide, buttonTall;
	GetSize( buttonWide, buttonTall );
	int imageWide, imageTall;
	m_image->GetSize( imageWide, imageTall );
	int textOffset = m_textPad;
	if ( m_textFirst )
	{
		m_image->SetPos( buttonWide - imageWide - m_imagePad, ( buttonTall - imageTall ) / 2 );
		m_image->Paint();
	}
	else
	{
		m_image->SetPos( m_imagePad, ( buttonTall - imageTall ) / 2 );
		m_image->Paint();
		textOffset += m_imagePad + imageWide;
	}
	int textTall, textWide;
	m_textImage->GetSize( textWide, textTall );
	int textSpace = buttonWide - imageWide - m_imagePad - 2 * m_textPad;
	if ( IsEnabled() )
		m_textImage->SetColor( m_textNormalColor );
	else
		m_textImage->SetColor( m_textDisabledColor );
	m_textImage->SetPos( textOffset + ( textSpace - textWide ) / 2, ( buttonTall - textTall ) / 2 );
	m_textImage->Paint();
	if ( HasFocus() && IsEnabled() )
		DrawFocusBorder( 3, 3, buttonWide - 4, buttonTall - 2 );
}

void CCareerButton::SetArmedBorder( IBorder *border )
{
	m_armedBorder = border;
	InvalidateLayout( false, false );
}

IBorder *CCareerButton::GetBorder( bool depressed, bool armed, bool selected, bool keyfocus )
{
	if ( !depressed && armed && IsEnabled() )
		return m_armedBorder;
	return Button::GetBorder( depressed, armed, selected, keyfocus );
}

void CCareerButton::ApplySchemeSettings( IScheme *pScheme )
{
	Button::ApplySchemeSettings( pScheme );
	SetDefaultBorder( pScheme->GetBorder( "CareerButtonBorder" ) );
	SetDepressedBorder( pScheme->GetBorder( "CareerButtonDepressedBorder" ) );
	m_armedBorder = pScheme->GetBorder( "CareerButtonArmedBorder" );
	m_textNormalColor = pScheme->GetColor( "BrightBaseText", Color( 0, 0, 0, 0 ) );
	m_textDisabledColor = pScheme->GetColor( "DisabledText1", Color( 0, 0, 0, 0 ) );
	m_textImage->SetColor( m_textNormalColor );
	m_image->SetColor( GetFgColor() );
	m_textImage->SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	m_textPad = atoi( pScheme->GetResourceString( "CareerButtonTextPad" ) );
	m_imagePad = atoi( pScheme->GetResourceString( "CareerButtonImagePad" ) );
	if ( IsProportional() )
	{
		m_textPad = GetProportionalScaledValue( m_textPad );
		m_imagePad = GetProportionalScaledValue( m_imagePad );
	}
	const int BufLen = 128;
	char buf[BufLen];
	GetText( buf, BufLen );
	m_textImage->SetText( buf );
	m_textImage->ResizeImageToContent();
	int buttonWide, buttonTall;
	GetSize( buttonWide, buttonTall );
	int imageWide, imageTall;
	m_image->GetSize( imageWide, imageTall );
	int textSpace = buttonWide - imageWide - m_imagePad - 2 * m_textPad;
	int textWide, textTall;
	m_textImage->GetContentSize( textWide, textTall );
	if ( textSpace < textWide )
		m_textImage->SetSize( textSpace, textTall );
	Color bgColor = pScheme->GetColor( "CareerButtonBG", Color( 0, 0, 0, 0 ) );
	SetDefaultColor( bgColor, bgColor );
	SetArmedColor( bgColor, bgColor );
	SetDepressedColor( bgColor, bgColor );
}

class CAutosaveLabel : public Label
{
protected:
	Color m_bgColor;
	vgui2::CBitmapImagePanel *m_pTopLeftPanel;
	vgui2::CBitmapImagePanel *m_pTopRightPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightPanel;
public:
	CAutosaveLabel( Panel *parent, const char *panelName, const char *text );
	virtual Color GetBgColor();
	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void PaintBackground();
	virtual void PerformLayout();
};

CAutosaveLabel::CAutosaveLabel( Panel *parent, const char *panelName, const char *text ) : Label( parent, panelName, text )
{
	m_pTopLeftPanel = new vgui2::CBitmapImagePanel( this, "TopLeftPanel", "gfx/career/round_corner_nw" );
	m_pTopRightPanel = new vgui2::CBitmapImagePanel( this, "TopRightPanel", "gfx/career/round_corner_ne" );
	m_pBottomLeftPanel = new vgui2::CBitmapImagePanel( this, "BottomLeftPanel", "gfx/career/round_corner_sw" );
	m_pBottomRightPanel = new vgui2::CBitmapImagePanel( this, "BottomRightPanel", "gfx/career/round_corner_se" );
}

void CAutosaveLabel::ApplySchemeSettings( IScheme *pScheme )
{
	Label::ApplySchemeSettings( pScheme );
	m_bgColor = GetSchemeColor( "AutosaveNoticeLabelBG", GetSchemeColor( "ControlBG", pScheme ), pScheme );
	Color cornerColor( 255, 255, 255, m_bgColor.a() );
	m_pTopLeftPanel->setImageColor( cornerColor );
	m_pTopRightPanel->setImageColor( cornerColor );
	m_pBottomLeftPanel->setImageColor( cornerColor );
	m_pBottomRightPanel->setImageColor( cornerColor );
	SetBorder( NULL );
}

void CAutosaveLabel::PerformLayout()
{
	int x, y, w, h;
	GetBounds( x, y, w, h );
	int textWide, textTall;
	GetContentSize( textWide, textTall );
	m_pTopLeftPanel->SetBounds( 0, 0, 20, 20 );
	m_pTopRightPanel->SetBounds( w - 20, 0, 20, 20 );
	m_pBottomLeftPanel->SetBounds( 0, h - 20, 20, 20 );
	m_pBottomRightPanel->SetBounds( w - 20, h - 20, 20, 20 );
}

void CAutosaveLabel::PaintBackground()
{
	surface()->DrawSetColor( m_bgColor );
	int x1, x2, y1, y2;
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
}

Color CAutosaveLabel::GetBgColor()
{
	return m_bgColor;
}

CCareerBaseFrame::CCareerBaseFrame( Panel *parent, const char *panelName, bool showTaskbarIcon )
	: Frame( parent, panelName, showTaskbarIcon, false )
{
	SetHDProportional( HD_PROPORTIONAL_FORCE_DISABLED );
	CCareerGame::Create();
	SetScheme( "CareerScheme" );
	SetProportional( true );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	m_pTitleBackground = new Label( this, "TitleBackground", "" );
	m_pPlayerName = new Label( this, "PlayerNameLabel", "" );
	m_pMissionPackName = new Label( this, "MissionPackNameLabel", "" );
	m_showImageBackground = false;
	m_pAutosaveNotice = new CAutosaveLabel( this, "AutosaveNoticeLabel", "" );
	m_pAutosaveNotice->MoveToFront();
	m_pAutosaveNotice->SetVisible( false );
	m_autosaveHideTime = 0.0f;
}

CCareerBaseFrame::~CCareerBaseFrame()
{
}

void CCareerBaseFrame::OnThink()
{
	float now = system()->GetFrameTime();
	if ( m_autosaveHideTime )
	{
		if ( HLSDK_UNLIKELY( now > m_autosaveHideTime ) )
		{
			if ( m_pAutosaveNotice )
				m_pAutosaveNotice->SetVisible( false );
			m_autosaveHideTime = 0.0f;
		}
		else if ( m_pAutosaveNotice )
			m_pAutosaveNotice->MoveToFront();
	}
}

void CCareerBaseFrame::ShowAutosaveNotice()
{
	if ( m_pAutosaveNotice )
	{
		m_autosaveHideTime = (float)system()->GetFrameTime() + 2.0f;
		m_pAutosaveNotice->SetVisible( true );
		m_pAutosaveNotice->MoveToFront();
	}
}

void CCareerBaseFrame::ApplySchemeSettings( IScheme *pScheme )
{
	Frame::ApplySchemeSettings( pScheme );
	m_pPlayerName->SetFgColor( pScheme->GetColor( "PlayerName", Color( 0, 0, 0, 0 ) ) );
	m_pMissionPackName->SetFgColor( pScheme->GetColor( "PlayerName", Color( 0, 0, 0, 0 ) ) );
	for ( int i = 0; i < m_buttons.GetCount(); ++i )
	{
		m_buttons[i]->SetArmedSound( "sound/UI/buttonrollover.wav" );
		m_buttons[i]->SetDepressedSound( "sound/UI/buttonclick.wav" );
		m_buttons[i]->SetReleasedSound( "sound/UI/buttonclickrelease.wav" );
	}
	CareerDefinition *pActiveCareer = TheCareerDefinitions->GetActiveCareerDefinition();
	if ( pActiveCareer )
	{
		m_bgFade.SetFade( pActiveCareer->GetBgStartColor(), pActiveCareer->GetBgEndColor(), 25.0f, ColorFade::down );
		m_pPlayerName->SetFgColor( pActiveCareer->GetTextColor() );
		m_pMissionPackName->SetFgColor( pActiveCareer->GetTextColor() );
	}
}

void CCareerBaseFrame::SetImageBackground( bool show )
{
	m_showImageBackground = show;
	if ( show )
	{
		int wide, tall;
		surface()->GetScreenSize( wide, tall );
		for ( int y = 0; y < BACKGROUND_ROWS; ++y )
		{
			for ( int x = 0; x < BACKGROUND_COLUMNS; ++x )
			{
				m_ImageID[y][x].imageID = surface()->CreateNewTextureID( false );
				char filename[512];
				sprintf( filename, "resource/background/SplashGrey_%d_%d", x, y );
				surface()->DrawSetTextureFile( m_ImageID[y][x].imageID, filename, 0, false );
				surface()->DrawGetTextureSize( m_ImageID[y][x].imageID, m_ImageID[y][x].width, m_ImageID[y][x].height );
			}
		}
	}
}

void CCareerBaseFrame::DrawBackgroundImage()
{
	int xpos = 0, ypos = 0;
	int wide, tall;
	GetSize( wide, tall );
	int swide, stall;
	surface()->GetScreenSize( swide, stall );
	float xScale = (float)swide / 1024.0f;
	float yScale = (float)stall / 768.0f;
	for ( int y = 0; y < BACKGROUND_ROWS; ++y )
	{
		xpos = 0;
		for ( int x = 0; x < BACKGROUND_COLUMNS; ++x )
		{
			bimage_t &bimage = m_ImageID[y][x];
			int dx = xpos;
			int dy = ypos;
			int dw = xpos + (int)ceilf( bimage.width * xScale );
			int dt = ypos + (int)ceilf( bimage.height * yScale );
			if ( x == 0 )
				dx = 0;
			if ( y == 0 )
				dy = 0;
			surface()->DrawSetColor( 255, 255, 255, 255 );
			surface()->DrawSetTexture( bimage.imageID );
			surface()->DrawTexturedRect( dx, dy, dw, dt );
			xpos += (int)ceilf( bimage.width * xScale );
		}
		ypos += (int)ceilf( m_ImageID[y][0].height * yScale );
	}
}

void CCareerBaseFrame::PaintBackground()
{
	if ( m_showImageBackground )
	{
		DrawBackgroundImage();
	}
	else
	{
		Frame::PaintBackground();
		int x, y, w, h;
		GetBounds( x, y, w, h );
		m_bgFade.DrawFade( x, y, w, h );
		m_pTitleBackground->GetBounds( x, y, w, h );
		Color col( 0, 0, 0, 0 );
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		col = pScheme->GetColor( "WindowTitleBG", col );
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );
		surface()->DrawSetColor( col );
		surface()->DrawFilledRect( x, y, x + w, y + h );
	}
}

int GetAlternateProportionalValueFromNormal( Panel *pPanel, int normalizedValue )
{
	int wide, tall;
	surface()->GetScreenSize( wide, tall );
	int proH, proW;
	pPanel->GetProportionalBase( proW, proH );
	double scaleH = (double)tall / proH;
	double scaleW = (double)wide / proW;
	double scale = scaleH > scaleW ? scaleW : scaleH;
	return (int)( normalizedValue * scale );
}

int GetAlternateProportionalValueFromScaled( Panel *pPanel, int scaledValue )
{
	return GetAlternateProportionalValueFromNormal( pPanel, pPanel->GetProportionalNormalizedValue( scaledValue ) );
}

void RepositionControl( Panel *pPanel )
{
	int x, y, w, h;
	pPanel->GetBounds( x, y, w, h );
	x = GetAlternateProportionalValueFromScaled( pPanel, x );
	y = GetAlternateProportionalValueFromScaled( pPanel, y );
	w = GetAlternateProportionalValueFromScaled( pPanel, w );
	h = GetAlternateProportionalValueFromScaled( pPanel, h );
	pPanel->SetBounds( x, y, w, h );
}

void CCareerBaseFrame::Activate()
{
	Frame::Activate();
	CareerDefinition *pActiveCareer = TheCareerDefinitions->GetActiveCareerDefinition();
	if ( pActiveCareer )
	{
		m_bgFade.SetFade( pActiveCareer->GetBgStartColor(), pActiveCareer->GetBgEndColor(), 25.0f, ColorFade::down );
		m_pPlayerName->SetFgColor( pActiveCareer->GetTextColor() );
		m_pMissionPackName->SetFgColor( pActiveCareer->GetTextColor() );
	}
	const int BufLen = 128;
	char name[32];
	strncpy( name, engine->pfnGetCvarString( "name" ), sizeof( name ) );
	name[sizeof( name ) - 1] = 0;
	char asciiDifficulty[32];
	sprintf( asciiDifficulty, "#Cstrike_Bot_Difficulty%d", TheCareerGame->GetDifficulty() );
	wchar_t wbuf[BufLen] = L"";
	wchar_t *tmp = wbuf;
	int len = BufLen;
	BufWPrintf( tmp, len, L"%s / %S", name, localize()->Find( asciiDifficulty ) );
	m_pPlayerName->SetText( wbuf );
	m_pMissionPackName->SetText( TheCareerDefinitions->GetActiveCareerDefinition()->GetTitle() );
}

void CCareerBaseFrame::PerformLayout()
{
	SetPos( 0, 0 );
	Frame::PerformLayout();
	if ( IsProportional() )
	{
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );
		int wide, tall;
		GetSize( wide, tall );
		if ( wide != screenW || tall != screenH )
		{
			SetSize( screenW, screenH );
			wide = GetAlternateProportionalValueFromScaled( this, wide );
			tall = GetAlternateProportionalValueFromScaled( this, tall );
			int offsetX = ( screenW - wide ) / 2;
			int offsetY = ( screenH - tall ) / 2;
			if ( !GetBuildGroup() || !GetBuildGroup()->GetPanelList() ) return;
			CUtlVector<PHandle> *panelList = GetBuildGroup()->GetPanelList();
			CUtlVector<Panel *> resizedPanels;
			CUtlVector<Panel *> movedPanels;
			for ( int i = 0; i < panelList->Count(); ++i )
			{
				PHandle handle = (*panelList)[i];
				Panel *panel = handle.Get();
				bool found = false;
				for ( int j = 0; j < resizedPanels.Count(); ++j )
				{
					if ( resizedPanels[j] == panel )
						found = true;
				}
				if ( panel )
				{
					if ( !found )
					{
						resizedPanels.AddToTail( panel );
						if ( m_pTitleBackground == panel )
							RepositionControl( m_pTitleBackground );
						else if ( this != panel )
							RepositionControl( panel );
					}
				}
			}
			for ( int i = 0; i < panelList->Count(); ++i )
			{
				PHandle handle = (*panelList)[i];
				Panel *panel = handle.Get();
				bool found = false;
				for ( int j = 0; j < movedPanels.Count(); ++j )
				{
					if ( movedPanels[j] == panel )
						found = true;
				}
				if ( panel )
				{
					if ( !found )
					{
						movedPanels.AddToTail( panel );
						if ( m_pTitleBackground == panel )
							panel->SetSize( screenW, offsetY + m_pTitleBackground->GetTall() );
						else if ( this != panel )
						{
							int x, y;
							panel->GetPos( x, y );
							panel->SetPos( x + offsetX, y + offsetY );
						}
					}
				}
			}
		}
	}
}
