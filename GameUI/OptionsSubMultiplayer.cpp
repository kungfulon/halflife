#include <OptionsSubMultiplayer.h>
#include "BitmapImagePanel.h"
#include "LabeledCommandComboBox.h"
#include "CvarTextEntry.h"
#include "CvarSlider.h"
#include "CvarToggleCheckButton.h"
#include "MultiplayerAdvancedDialog.h"
#include "EngineInterface.h"
#include "ModInfo.h"
#include "LogoFile.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/Controls.h"
#include "vgui/ISurface.h"
#include "vgui/KeyValues.h"
#include "FileSystem.h"
#include "UtlBuffer.h"
#include "utlsymbol.h"
#include <wchar.h>
#include "shared_util.h"
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

using namespace vgui2;

bool CaselessStringLessThan( const CUtlSymbol &lhs, const CUtlSymbol &rhs );

struct ColorItem_t
{
	char *name;
	int r;
	int g;
	int b;
};

static const ColorItem_t itemlist[] =
{
	{ "#Valve_Orange", 255, 120, 24 },
	{ "#Valve_Yellow", 225, 180, 24 },
	{ "#Valve_Blue", 0, 60, 255 },
	{ "#Valve_Ltblue", 0, 167, 255 },
	{ "#Valve_Green", 0, 167, 0 },
	{ "#Valve_Red", 255, 43, 0 },
	{ "#Valve_Brown", 123, 73, 0 },
	{ "#Valve_Ltgray", 100, 100, 100 },
	{ "#Valve_Dkgray", 36, 36, 36 }
};

static const ColorItem_t s_crosshairColors[] =
{
	{ "#Valve_Green", 50, 250, 50 },
	{ "#Valve_Red", 250, 50, 50 },
	{ "#Valve_Blue", 50, 50, 250 },
	{ "#Valve_Yellow", 250, 250, 50 },
	{ "#Valve_Ltblue", 50, 250, 250 }
};

class CrosshairImagePanel : public ImagePanel
{
protected:
	int m_R;
	int m_G;
	int m_B;
	int m_barSize;
	int m_barGap;
	CCvarToggleCheckButton *m_pAdditive;

public:
	CrosshairImagePanel( Panel *parent, const char *name, CCvarToggleCheckButton *pAdditive );
	virtual void Paint();
	void UpdateCrosshair( int r, int g, int b, int size );
};

CrosshairImagePanel::CrosshairImagePanel( Panel *parent, const char *name, CCvarToggleCheckButton *pAdditive )
	: ImagePanel( parent, name )
{
	SetHDProportional( true );
	m_pAdditive = pAdditive;
	UpdateCrosshair( 50, 250, 50, 0 );
}

void CrosshairImagePanel::UpdateCrosshair( int r, int g, int b, int size )
{
	m_R = r;
	m_G = g;
	m_B = b;
	int screenWide, screenTall;
	surface()->GetScreenSize( screenWide, screenTall );
	if ( size == 0 )
	{
		if ( screenWide <= 640 ) size = 1;
		else if ( screenWide < 1024 ) size = 2;
		else size = 3;
	}
	int scaleBase;
	switch ( size )
	{
	case 3:
		scaleBase = 640;
		break;
	case 2:
		scaleBase = 800;
		break;
	default:
		scaleBase = 1024;
		break;
	}
	m_barSize = 9 * screenWide / scaleBase;
	m_barGap = 5 * screenWide / scaleBase;
}

void CrosshairImagePanel::Paint()
{
	Panel::Paint();
	if ( m_pAdditive )
	{
		int wide, tall;
		GetSize( wide, tall );
		int a = 255;
		bool additive = m_pAdditive->IsSelected();
		if ( additive )
		{
			engine->pfnFillRGBA( wide / 2 - m_barGap - m_barSize + 1, tall / 2, m_barSize, 1, m_R, m_G, m_B, a );
			engine->pfnFillRGBA( wide / 2 + m_barGap, tall / 2, m_barSize, 1, m_R, m_G, m_B, a );
			engine->pfnFillRGBA( wide / 2, tall / 2 - m_barGap - m_barSize + 1, 1, m_barSize, m_R, m_G, m_B, a );
			engine->pfnFillRGBA( wide / 2, tall / 2 + m_barGap, 1, m_barSize, m_R, m_G, m_B, a );
		}
		else
		{
			engine->pfnFillRGBABlend( wide / 2 - m_barGap - m_barSize + 1, tall / 2, m_barSize, 1, m_R, m_G, m_B, a );
			engine->pfnFillRGBABlend( wide / 2 + m_barGap, tall / 2, m_barSize, 1, m_R, m_G, m_B, a );
			engine->pfnFillRGBABlend( wide / 2, tall / 2 - m_barGap - m_barSize + 1, 1, m_barSize, m_R, m_G, m_B, a );
			engine->pfnFillRGBABlend( wide / 2, tall / 2 + m_barGap, 1, m_barSize, m_R, m_G, m_B, a );
		}
	}
}

COptionsSubMultiplayer::COptionsSubMultiplayer( Panel *parent )
	: PropertyPage( parent, "OptionsSubMultiplayer", true )
{
	Button *advanced = new Button( this, "Advanced", "#GameUI_AdvancedEllipsis" );
	advanced->SetCommand( "Advanced" );
	new Label( this, "NameLabel", "#GameUI_PlayerName" );
	m_pNameTextEntry = new CCvarTextEntry( this, "NameEntry", "name" );
	m_pNameTextEntry->SetCatchEnterKey( true );
	m_pPrimaryColorSlider = new CCvarSlider( this, "Primary Color Slider", "#GameUI_PrimaryColor", 0.0f, 255.0f, "topcolor", false );
	m_pSecondaryColorSlider = new CCvarSlider( this, "Secondary Color Slider", "#GameUI_SecondaryColor", 0.0f, 255.0f, "bottomcolor", false );
	m_pHighQualityModelCheckBox = new CCvarToggleCheckButton( this, "High Quality Models", "#GameUI_HighModels", "cl_himodels" );
	m_pModelList = new CLabeledCommandComboBox( this, "Player model" );
	InitModelList( m_pModelList );
	m_pLogoList = new CLabeledCommandComboBox( this, "SpraypaintList" );
	m_LogoName[0] = 0;
	InitLogoList( m_pLogoList );
	m_pColorList = new CLabeledCommandComboBox( this, "SpraypaintColor" );
	const char *currentcolor = engine->pfnGetCvarString( "cl_logocolor" );
	int count = sizeof( itemlist ) / sizeof( itemlist[0] );
	int selected = 0;
	for ( int i = 0; i < count; ++i )
	{
		if ( currentcolor && !strcasecmp( currentcolor, itemlist[i].name ) ) selected = i;
		char command[256];
		sprintf( command, "cl_logocolor %s\n", itemlist[i].name );
		m_pColorList->AddItem( itemlist[i].name, command );
	}
	m_pColorList->SetInitialItem( selected );
	m_pColorList->AddActionSignalTarget( this );
	m_pModelImage = new ::CBitmapImagePanel( this, "ModelImage", NULL );
	m_pModelImage->AddActionSignalTarget( this );
	m_pLogoImage = new ::CBitmapImagePanel( this, "LogoImage", NULL );
	m_pLogoImage->AddActionSignalTarget( this );
	m_nTopColor = 30;
	m_nBottomColor = 6;
	m_pCrosshairImage = NULL;
	m_pCrosshairColorComboBox = NULL;
	m_pCrosshairSize = NULL;
	m_pCrosshairTranslucencyCheckbox = NULL;
	m_displayedCrosshairColorRed = -1;
	m_displayedCrosshairColorGreen = -1;
	m_displayedCrosshairColorBlue = -1;
	if ( !strcasecmp( gEngfuncs.pfnGetGameDirectory(), "czero" ) ||
		!strcasecmp( gEngfuncs.pfnGetGameDirectory(), "terror" ) ||
		!strcasecmp( gEngfuncs.pfnGetGameDirectory(), "cstrike" ) ||
		!strcasecmp( gEngfuncs.pfnGetGameDirectory(), "cstrike_beta" ) )
	{
		m_displayedCrosshairColorRed = 50;
		m_displayedCrosshairColorGreen = 250;
		m_displayedCrosshairColorBlue = 50;
		m_pCrosshairColorComboBox = new ComboBox( this, "CrosshairColorComboBox", 6, false );
		InitCrosshairColorEntries();
		m_pCrosshairSize = new CLabeledCommandComboBox( this, "CrosshairSizeComboBox" );
		m_pCrosshairTranslucencyCheckbox = new CCvarToggleCheckButton( this, "CrosshairTranslucencyCheckbox", "#GameUI_Translucent", "cl_crosshair_translucent" );
		InitCrosshairSizeList( m_pCrosshairSize );
		m_pCrosshairImage = new CrosshairImagePanel( this, "CrosshairImage", m_pCrosshairTranslucencyCheckbox );
		RedrawCrosshairImage();
	}
	m_nLogoR = 255;
	m_nLogoG = 255;
	m_nLogoB = 255;
	Button *pAcceptButton = new Button( this, "OK", "#GameUI_OK" );
	Button *pApplyButton = new Button( this, "Apply", "#GameUI_Apply" );
	Button *pCancelButton = new Button( this, "Cancel", "#GameUI_Cancel" );
	LoadControlSettings( "Resource/OptionsSubMultiplayer.res", NULL );
	pAcceptButton->SetEnabled( false );
	pAcceptButton->SetVisible( false );
	pApplyButton->SetEnabled( false );
	pApplyButton->SetVisible( false );
	pCancelButton->SetEnabled( false );
	pCancelButton->SetVisible( false );
	if ( m_pCrosshairImage ) m_pCrosshairImage->SetImageSize( GetProportionalScaledValue( 64 ), GetProportionalScaledValue( 64 ) );
	if ( ModInfo().NoModels() )
	{
		if ( m_pModelImage ) m_pModelImage->SetVisible( false );
		if ( m_pModelList ) m_pModelList->SetVisible( false );
		if ( m_pPrimaryColorSlider ) m_pPrimaryColorSlider->SetVisible( false );
		if ( m_pSecondaryColorSlider ) m_pSecondaryColorSlider->SetVisible( false );
		Panel *pTempPanel = FindChildByName( "Label1", false );
		if ( pTempPanel ) pTempPanel->SetVisible( false );
		pTempPanel = FindChildByName( "Colors", false );
		if ( pTempPanel ) pTempPanel->SetVisible( false );
	}
	if ( ModInfo().NoHiModel() )
	{
		if ( m_pHighQualityModelCheckBox ) m_pHighQualityModelCheckBox->SetVisible( false );
	}
}

COptionsSubMultiplayer::~COptionsSubMultiplayer() {}

void COptionsSubMultiplayer::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Advanced" ) )
	{
		if ( !m_hMultiplayerAdvancedDialog.Get() ) m_hMultiplayerAdvancedDialog.Set( new CMultiplayerAdvancedDialog( this ) );
		m_hMultiplayerAdvancedDialog.Get()->Activate();
	}
	else if ( !strcasecmp( command, "ShowKeyboard" ) ) engine->pfnClientCmd( "show_osk 609 273" );
	Panel::OnCommand( command );
}

void COptionsSubMultiplayer::InitLogoList( CLabeledCommandComboBox *cb )
{
	filesystem()->RemoveFile( "logos/remapped.bmp", "GAMECONFIG" );
	filesystem()->RemoveFile( "logos/remapped.bmp", "GAME" );
	filesystem()->RemoveFile( "logos/remapped.bmp", NULL );
	CUtlRBTree<CUtlSymbol, short> treeMapNames;
	treeMapNames.SetLessFunc( CaselessStringLessThan );
	FileFindHandle_t fh;
	char directory[512];
	const char *logofile = engine->pfnGetCvarString( "cl_logofile" );
	sprintf( directory, "logos/*.bmp" );
	const char *fn = filesystem()->FindFirst( directory, &fh, NULL );
	int i;
	while ( fn )
	{
		if ( !strcasecmp( fn, "remapped.bmp" ) ) goto nextFile;
		if ( !fn[0] || fn[0] == '.' ) goto nextFile;
		char filename[512];
		strcpy( filename, fn );
		if ( strlen( filename ) > 3 ) filename[strlen( filename ) - 4] = 0;
		if ( treeMapNames.Find( filename ) == treeMapNames.InvalidIndex() ) treeMapNames.Insert( filename );
nextFile:
		fn = filesystem()->FindNext( fh );
	}
	filesystem()->FindClose( fh );
	int iItem = 0;
	for ( i = treeMapNames.FirstInorder(); i != treeMapNames.InvalidIndex(); i = treeMapNames.NextInorder( i ) )
	{
		cb->AddItem( treeMapNames[i].String(), "" );
		if ( !strcasecmp( treeMapNames[i].String(), logofile ) ) cb->SetInitialItem( iItem );
		++iItem;
	}
}

void COptionsSubMultiplayer::InitModelList( CLabeledCommandComboBox *cb )
{
	filesystem()->RemoveFile( "models/player/remapped.bmp", "GAMECONFIG" );
	filesystem()->RemoveFile( "models/player/remapped.bmp", "GAME" );
	filesystem()->RemoveFile( "models/player/remapped.bmp", NULL );
	char cmdstring[256];
	char currentmodel[64];
	int c = 0;
	int selected = 0;
	char *p = engine->pfnGetCvarString( "model" );
	currentmodel[0] = 0;
	if ( p )
	{
		strncpy( currentmodel, p, sizeof( currentmodel ) );
		currentmodel[sizeof( currentmodel ) - 1] = 0;
	}
	FileFindHandle_t findHandle;
	const char *filename = filesystem()->FindFirst( "models/player/*.*", &findHandle, NULL );
	while ( filename )
	{
		if ( !filesystem()->FindIsDirectory( findHandle ) || filename[0] == '.' ) goto nextModel;
		if ( cb->HasItem( filename ) ) goto nextModel;
		snprintf( cmdstring, sizeof( cmdstring ), "model %s\n", filename );
		if ( !strcasecmp( currentmodel, filename ) ) selected = c;
		cb->AddItem( filename, cmdstring );
		++c;
	nextModel:
		filename = filesystem()->FindNext( findHandle );
	}
	filesystem()->FindClose( findHandle );
	cb->SetInitialItem( selected );
}

void COptionsSubMultiplayer::InitCrosshairColorEntries()
{
	// Default to green when the setting is unavailable.
	// An empty token still passes through atoi.
	int r = 50;
	int g = 250;
	int b = 50;

	// Advance the parser only after reading a token.
	const char *val = engine->pfnGetCvarString( "cl_crosshair_color" );
	if ( val )
	{
		val = SharedParse( val );
		const char *token = SharedGetToken();

		// Red
		if ( token )
		{
			r = atoi( token );

			val = SharedParse( val );
			token = SharedGetToken();
		}

		// Green
		if ( token )
		{
			g = atoi( token );

			val = SharedParse( val );
			token = SharedGetToken();
		}

		// Blue
		if ( token )
		{
			b = atoi( token );
		}
	}

	if ( m_pCrosshairColorComboBox )
	{
		int selection = 0;

		KeyValues *data = new KeyValues( "data" );

		// Reuse the same keys for each AddItem call.
		data->Clear();

		// Select the preset matching all three color components.
		int count = sizeof( s_crosshairColors ) / sizeof( s_crosshairColors[0] );
		int selected = 0;
		for ( int i = 0; i < count; ++i )
		{
			data->SetInt( "red", s_crosshairColors[i].r );
			data->SetInt( "green", s_crosshairColors[i].g );
			data->SetInt( "blue", s_crosshairColors[i].b );
			m_pCrosshairColorComboBox->AddItem( s_crosshairColors[i].name, data );

			if ( r == s_crosshairColors[i].r && g == s_crosshairColors[i].g && b == s_crosshairColors[i].b )
			{
				selection = i;
			}
		}

		m_pCrosshairColorComboBox->ActivateItemByRow( selection );
		(void)selected;
		data->deleteThis();
	}

	// Update the preview even when the preset control is absent.
	RedrawCrosshairImage();
}

void COptionsSubMultiplayer::RedrawCrosshairImage()
{
	if ( !m_pCrosshairColorComboBox ) return;
	bool enableApplyButton = false;
	KeyValues *data = m_pCrosshairColorComboBox->GetActiveItemUserData();
	int r = data->GetInt( "red", 0 );
	int g = data->GetInt( "green", 0 );
	int b = data->GetInt( "blue", 0 );
	enableApplyButton = r != m_displayedCrosshairColorRed || g != m_displayedCrosshairColorGreen || b != m_displayedCrosshairColorBlue;
	if ( enableApplyButton )
	{
		m_displayedCrosshairColorRed = r;
		m_displayedCrosshairColorGreen = g;
		m_displayedCrosshairColorBlue = b;
	}
	if ( enableApplyButton ) OnApplyButtonEnable();
	if ( m_pCrosshairImage && m_pCrosshairSize )
	{
		int size = m_pCrosshairSize->GetActiveItem();
		m_pCrosshairImage->UpdateCrosshair( m_displayedCrosshairColorRed, m_displayedCrosshairColorGreen, m_displayedCrosshairColorBlue, size );
	}
}

void COptionsSubMultiplayer::InitCrosshairSizeList( CLabeledCommandComboBox *cb )
{
	if ( !cb ) return;
	cb->Reset();
	cb->AddItem( "#GameUI_Auto", "cl_crosshair_size auto" );
	cb->AddItem( "#GameUI_Small", "cl_crosshair_size small" );
	cb->AddItem( "#GameUI_Medium", "cl_crosshair_size medium" );
	cb->AddItem( "#GameUI_Large", "cl_crosshair_size large" );
	char *val = engine->pfnGetCvarString( "cl_crosshair_size" );
	if ( !val || !strcasecmp( "auto", val ) ) cb->SetInitialItem( 0 );
	else if ( !strcasecmp( "small", val ) ) cb->SetInitialItem( 1 );
	else if ( !strcasecmp( "medium", val ) ) cb->SetInitialItem( 2 );
	else if ( !strcasecmp( "large", val ) ) cb->SetInitialItem( 3 );
	else cb->SetInitialItem( 0 );
}

void COptionsSubMultiplayer::RemapLogo()
{
	char logoname[256];
	m_pLogoList->GetText( logoname, sizeof( logoname ) );
	if ( !logoname[0] ) return;
	char texture[256];
	sprintf( texture, "logos/%s.tga", logoname );
	if ( filesystem()->FileExists( texture ) )
	{
		sprintf( texture, "logos/%s", logoname );
		m_pColorList->SetEnabled( false );
	}
	else
	{
		strcpy( texture, "logos/remapped" );
		int r, g, b;
		const char *colorname = m_pColorList->GetActiveItemCommand();
		if ( !colorname || !colorname[0] ) return;
		ColorForName( colorname + 13, r, g, b );
		RemapLogoPalette( logoname, r, g, b );
		m_pColorList->SetEnabled( true );
	}
	m_pLogoImage->setTexture( texture );
}

void COptionsSubMultiplayer::RemapModel()
{
	char modelname[256];
	m_pModelList->GetText( modelname, sizeof( modelname ) );
	if ( modelname[0] )
	{
		char texture[256];
		strcpy( texture, "models/player/remapped" );
		RemapPalette( modelname, m_nTopColor, m_nBottomColor );
		m_pModelImage->setTexture( texture );
	}
}

void COptionsSubMultiplayer::OnTextChanged( Panel *panel )
{
	if ( panel != m_pNameTextEntry )
	{
		RemapModel();
		RemapLogo();
		RedrawCrosshairImage();
	}
}

void COptionsSubMultiplayer::OnSliderMoved( KeyValues *data )
{
	m_nTopColor = m_pPrimaryColorSlider->GetSliderValue();
	m_nBottomColor = m_pSecondaryColorSlider->GetSliderValue();
	RemapModel();
	RedrawCrosshairImage();
}

void COptionsSubMultiplayer::OnApplyButtonEnable()
{
	PostMessage( GetParent(), new KeyValues( "ApplyButtonEnable" ), 0.0f );
	InvalidateLayout( false, false );
}

static void PaletteHueReplace( RGBQUAD *palSrc, int newHue, int Start, int end )
{
	int i;
	float r, b, g;
	float maxcol, mincol;
	float hue, val, sat;
	if ( newHue >= end ) return;
	hue = newHue * ( 360.0 / 255.0 );
	for ( i = Start; i <= end; ++i )
	{
		b = palSrc[i].rgbBlue;
		g = palSrc[i].rgbGreen;
		r = palSrc[i].rgbRed;
		maxcol = std::max( std::max( r, g ), b ) / 255.0f;
		mincol = std::min( std::min( r, g ), b ) / 255.0f;
		val = maxcol;
		sat = ( maxcol - mincol ) / maxcol;
		r = val;
		b = ( 1.0f - sat ) * val;
		g = b;
		if ( hue <= 120.0f )
		{
			if ( hue < 60.0f ) g = ( val - g ) * hue / ( 120.0f - hue ) + g;
			else
			{
				r = ( 120.0f - hue ) * ( val - g ) / hue + g;
				g = val;
			}
		}
		else if ( hue <= 240.0f )
		{
			r = g;
			if ( hue < 180.0f )
			{
				b = ( hue - 120.0f ) * ( val - g ) / ( 240.0f - hue ) + g;
				g = val;
			}
			else
			{
				g = ( 240.0f - hue ) * ( val - g ) / ( hue - 120.0f ) + g;
				b = val;
			}
		}
		else
		{
			if ( hue < 300.0f )
			{
				b = val;
				r = ( hue - 240.0f ) * ( val - g ) / ( 360.0f - hue ) + g;
			}
			else b = ( 360.0f - hue ) * ( val - g ) / ( hue - 240.0f ) + g;
		}
		palSrc[i].rgbBlue = (int)( b * 255 );
		palSrc[i].rgbGreen = (int)( g * 255 );
		palSrc[i].rgbRed = (int)( r * 255 );
	}
}

void COptionsSubMultiplayer::RemapPalette( char *filename, int topcolor, int bottomcolor )
{
	char infile[256];
	char outfile[256];
	FileHandle_t file;
	CUtlBuffer outbuffer( 20 * 1024, 20 * 1024, false );
	snprintf( infile, sizeof( infile ), "models/player/%s/%s.bmp", filename, filename );
	sprintf( outfile, "models/player/remapped.bmp" );
	file = filesystem()->Open( infile, "rb", NULL );
	if ( !file ) return;
	BITMAPFILEHEADER bmfHeader;
	DWORD dwBitsSize, dwFileSize;
	LPBITMAPINFO lpbmi;
	dwFileSize = filesystem()->Size( file );
	filesystem()->Read( &bmfHeader, sizeof( bmfHeader ), file );
	outbuffer.Put( &bmfHeader, sizeof( bmfHeader ) );
	if ( bmfHeader.bfType == 0x4d42 )
	{
		dwBitsSize = dwFileSize - sizeof( bmfHeader );
		char *pDIB = (char *)malloc( dwBitsSize );
		filesystem()->Read( pDIB, dwBitsSize, file );
		lpbmi = (LPBITMAPINFO)pDIB;
		PaletteHueReplace( lpbmi->bmiColors, topcolor, 192, 223 );
		PaletteHueReplace( lpbmi->bmiColors, bottomcolor, 160, 191 );
		outbuffer.Put( pDIB, dwBitsSize );
		free( pDIB );
	}
	filesystem()->Close( file );
	filesystem()->RemoveFile( outfile, "GAMECONFIG" );
	filesystem()->CreateDirHierarchy( "models/player", "GAMECONFIG" );
	file = filesystem()->Open( outfile, "wb", "GAMECONFIG" );
	if ( file )
	{
		filesystem()->Write( outbuffer.Base(), outbuffer.TellPut(), file );
		filesystem()->Close( file );
	}
}

void COptionsSubMultiplayer::ColorForName( const char *colorname, int &r, int &g, int &b )
{
	r = g = b = 0;
	int count = sizeof( itemlist ) / sizeof( itemlist[0] );
	for ( int i = 0; i < count; ++i )
	{
		if ( !strncasecmp( colorname, itemlist[i].name, strlen( itemlist[i].name ) ) )
		{
			r = itemlist[i].r;
			g = itemlist[i].g;
			b = itemlist[i].b;
			break;
		}
	}
}

void COptionsSubMultiplayer::RemapLogoPalette( char *filename, int r, int g, int b )
{
	char infile[256];

	FileHandle_t file;
	CUtlBuffer outbuffer( 20 * 1024, 20 * 1024, false );

	sprintf( infile, "logos/%s.bmp", filename );
	file = filesystem()->Open( infile, "rb", NULL );
	if ( !file )
		return;

	// Keep the bitmap file header intact.
	BITMAPFILEHEADER bmfHeader;
	DWORD dwBitsSize, dwFileSize;
	LPBITMAPINFO lpbmi;
	dwFileSize = filesystem()->Size( file );

	filesystem()->Read( &bmfHeader, sizeof( bmfHeader ), file );

	outbuffer.Put( &bmfHeader, sizeof( bmfHeader ) );

	if ( bmfHeader.bfType == 0x4d42 )
	{
		dwBitsSize = dwFileSize - sizeof( bmfHeader );

		char *pDIB = (char *)malloc( dwBitsSize );

		filesystem()->Read( pDIB, dwBitsSize, file );
		lpbmi = (LPBITMAPINFO)pDIB;

		// Scale the selected color by the palette index divided by 256.
		// ColorForName supplies components in the range 0 through 255.
		{
			float f = 0.0f;
			lpbmi->bmiHeader.biClrUsed = 256;

			for ( int i = 0; (DWORD)i < lpbmi->bmiHeader.biClrUsed; ++i )
			{
				float t = f / lpbmi->bmiHeader.biClrUsed;
				lpbmi->bmiColors[i].rgbRed = (BYTE)( t * r );
				lpbmi->bmiColors[i].rgbGreen = (BYTE)( t * g );
				lpbmi->bmiColors[i].rgbBlue = (BYTE)( t * b );
				f += 1.0f;
			}
		}
		outbuffer.Put( pDIB, dwBitsSize );

		// The buffer now owns a copy of the bitmap data.
		free( pDIB );
	}

	filesystem()->Close( file );

	// Replace the remapped logo in the game configuration directory.
	char outfile[256];
	sprintf( outfile, "logos/remapped.bmp" );
	filesystem()->RemoveFile( outfile, "GAMECONFIG" );
	filesystem()->CreateDirHierarchy( "logos", "GAMECONFIG" );
	file = filesystem()->Open( outfile, "wb", "GAMECONFIG" );
	if ( file )
	{
		filesystem()->Write( outbuffer.Base(), outbuffer.TellPut(), file );
		filesystem()->Close( file );
	}
}

void COptionsSubMultiplayer::OnResetData() {}

void COptionsSubMultiplayer::OnApplyChanges()
{
	m_pPrimaryColorSlider->ApplyChanges();
	m_pSecondaryColorSlider->ApplyChanges();
	m_pModelList->ApplyChanges();
	m_pLogoList->ApplyChanges();
	m_pLogoList->GetText( m_LogoName, sizeof( m_LogoName ) );
	m_pColorList->ApplyChanges();
	m_pHighQualityModelCheckBox->ApplyChanges();
	m_pNameTextEntry->ApplyChanges( false );
	if ( m_pCrosshairSize ) m_pCrosshairSize->ApplyChanges();
	if ( m_pCrosshairTranslucencyCheckbox ) m_pCrosshairTranslucencyCheckbox->ApplyChanges();
	ApplyCrosshairColorChanges();
	const char *colorname = m_pColorList->GetActiveItemCommand();
	if ( !colorname || !colorname[0] ) return;
	char cmd[512];
	snprintf( cmd, sizeof( cmd ) - 1, "cl_logofile %s\n", m_LogoName );
	engine->pfnClientCmd( cmd );
	char infile[256];
	sprintf( infile, "logos/%s.tga", m_LogoName );
	if ( filesystem()->FileExists( infile ) )
	{
		UpdateLogoWADFromTGA( infile );
		return;
	}
	int r, g, b;
	ColorForName( colorname + 13, r, g, b );
	strcpy( infile, "logos/remapped.bmp" );
	FileHandle_t file = filesystem()->Open( infile, "rb", NULL );
	if ( file )
	{
		BITMAPFILEHEADER bmfHeader;
		DWORD dwBitsSize, dwFileSize;
		dwFileSize = filesystem()->Size( file );
		filesystem()->Read( &bmfHeader, sizeof( bmfHeader ), file );
		if ( bmfHeader.bfType == 0x4d42 )
		{
			dwBitsSize = dwFileSize - sizeof( bmfHeader );
			char *pDIB = (char *)malloc( dwBitsSize );
			void *hDIB = pDIB;
			filesystem()->Read( pDIB, dwBitsSize, file );
			UpdateLogoWAD( hDIB, r, g, b );
			free( pDIB );
		}
		filesystem()->Close( file );
	}
}

void COptionsSubMultiplayer::ApplyCrosshairColorChanges()
{
	char cmd[256];
	cmd[0] = 0;
	if ( m_displayedCrosshairColorRed == -1 || m_displayedCrosshairColorGreen == -1 || m_displayedCrosshairColorBlue == -1 )
		return;
	sprintf( cmd, "%d %d %d", m_displayedCrosshairColorRed, m_displayedCrosshairColorGreen, m_displayedCrosshairColorBlue );
	engine->Cvar_Set( "cl_crosshair_color", cmd );
}
