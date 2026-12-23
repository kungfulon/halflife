#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ISystem.h"
#include "vgui/KeyValues.h"
#include "IKeyValues.h"
#include "VGUI_Border.h"
#include "bitmap.h"
#include "vgui_internal.h"
#include "utlrbtree.h"
#include "UtlVector.h"
#include <stdio.h>
#include <string.h>
#include "../../common/stricmp.h"

using namespace vgui2;

extern IKeyValues *g_pKeyValues;

class CScheme : public IScheme
{
public:
	CScheme();
	virtual const char *GetResourceString( const char *stringName );
	virtual IBorder *GetBorder( const char *borderName );
	virtual HFont GetFont( const char *fontName, bool proportional );
	virtual HFont GetFontEx( const char *fontName, bool proportional, bool hdProportional );
	virtual Color GetColor( const char *colorName, Color defaultColor );
	void Shutdown( bool full );
	void LoadFromFile( const char *inFilename, const char *inTag, KeyValues *inKeys );
	const char *GetName() { return tag; }
	const char *GetFileName() { return fileName; }

private:
	const char *GetMungedFontName( const char *fontName, const char *scheme, bool proportional, bool bHDProportional );
	void LoadFonts();
	void LoadBorders();
	HFont FindFontInAliasList( const char *fontName );
	int GetAdjustedFontHeightForCurrentLanguage( int tall );

	char fileName[256];
	char tag[64];

	KeyValues *data;
	KeyValues *baseSettings;
	KeyValues *colors;

	struct SchemeBorder_t
	{
		Border *border;
		int borderSymbol;
		bool bSharedBorder;
	};

	CUtlVector<SchemeBorder_t> m_BorderList;
	IBorder *_baseBorder;
	KeyValues *_borders;

	struct fontalias_t
	{
		char _fontName[64];
		HFont _font;
	};
	CUtlVector<fontalias_t> _fontAliases;
};

class CSchemeManager : public ISchemeManager
{
public:
	CSchemeManager();
	virtual ~CSchemeManager();
	virtual HScheme LoadSchemeFromFile( const char *fileName, const char *tag );
	virtual void ReloadSchemes();
	virtual HScheme GetDefaultScheme();
	virtual HScheme GetScheme( const char *tag );
	virtual IImage *GetImage( const char *imageName, bool hardwareFiltered );
	virtual HTexture GetImageID( const char *imageName, bool hardwareFiltered );
	virtual IScheme *GetIScheme( HScheme scheme );
	virtual void Shutdown( bool full );
	virtual float GetProportionalScale();
	virtual int GetProportionalScaledValue( int normalizedValue );
	virtual int GetHDProportionalScaledValue( int normalizedValue );
	virtual int GetProportionalNormalizedValue( int scaledValue );
	virtual int GetHDProportionalNormalizedValue( int scaledValue );

private:
	HScheme FindLoadedScheme( const char *fileName );

	CUtlVector<CScheme *> _scheme;
	struct CachedBitmapHandle_t
	{
		Bitmap *bitmap;
	};
	static const char *s_pszSearchString;
	CUtlRBTree<CachedBitmapHandle_t, int> m_Bitmaps;
	static bool BitmapHandleSearchFunc( const CachedBitmapHandle_t &lhs, const CachedBitmapHandle_t &rhs );
};

const char *CSchemeManager::s_pszSearchString = NULL;

bool CSchemeManager::BitmapHandleSearchFunc( const CSchemeManager::CachedBitmapHandle_t &lhs, const CSchemeManager::CachedBitmapHandle_t &rhs )
{
	if ( lhs.bitmap && rhs.bitmap )
		return stricmp( lhs.bitmap->GetName(), rhs.bitmap->GetName() ) > 0;

	if ( lhs.bitmap )
		return stricmp( lhs.bitmap->GetName(), s_pszSearchString ) > 0;
	return stricmp( s_pszSearchString, rhs.bitmap->GetName() ) > 0;
}

CSchemeManager g_Scheme;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CSchemeManager, ISchemeManager, VGUI_SCHEME_INTERFACE_VERSION, g_Scheme );

namespace vgui2
{
	ISchemeManager *g_pScheme = &g_Scheme;
}

CSchemeManager::CSchemeManager()
{
	CScheme *nullScheme = new CScheme;
	_scheme.AddToTail( nullScheme );
	m_Bitmaps.SetLessFunc( BitmapHandleSearchFunc );
}

CSchemeManager::~CSchemeManager()
{
	for ( int i = 0; i < m_Bitmaps.MaxElement(); ++i )
	{
		if ( m_Bitmaps.IsValidIndex( i ) )
			delete m_Bitmaps[i].bitmap;
	}
	m_Bitmaps.RemoveAll();
	Shutdown( false );
}

IScheme *CSchemeManager::GetIScheme( HScheme scheme )
{
	return _scheme[scheme];
}

void CSchemeManager::Shutdown( bool full )
{
	for ( int i = 1; i < _scheme.Count(); ++i )
		_scheme[i]->Shutdown( full );
}

HScheme CSchemeManager::FindLoadedScheme( const char *fileName )
{
	for ( int i = 1; i < _scheme.Count(); ++i )
	{
		const char *schemeFileName = _scheme[i]->GetFileName();
		if ( !stricmp( schemeFileName, fileName ) )
			return i;
	}
	return 0;
}

CScheme::CScheme()
{
	fileName[0] = 0;
	tag[0] = 0;

	data = NULL;
	baseSettings = NULL;
	colors = NULL;
	_baseBorder = NULL;
	_borders = NULL;
}

HScheme CSchemeManager::LoadSchemeFromFile( const char *fileName, const char *tag )
{
	HScheme hScheme = FindLoadedScheme( fileName );
	if ( hScheme )
		return hScheme;

	KeyValues *data = new KeyValues( "Scheme" );
	bool result = data->LoadFromFile( g_pFileSystem, fileName, "SKIN" );
	if ( !result )
		result = data->LoadFromFile( g_pFileSystem, fileName );
	if ( !result )
	{
		data->deleteThis();
		return 0;
	}

	CScheme *newScheme = new CScheme;
	newScheme->LoadFromFile( fileName, tag, data );
	return _scheme.AddToTail( newScheme );
}

void CScheme::LoadFromFile( const char *inFilename, const char *inTag, KeyValues *inKeys )
{
	strncpy( fileName, inFilename, sizeof( fileName ) );
	fileName[sizeof( fileName ) - 1] = 0;
	data = inKeys;

	baseSettings = data->FindKey( "BaseSettings", true );
	colors = data->FindKey( "Colors", true );
	KeyValues *name = data->FindKey( "Name", true );
	name->SetString( "Name", inTag );

	if ( inTag )
		strncpy( tag, inTag, sizeof( tag ) );
	else
		strcpy( tag, "default" );

	if ( baseSettings->FindKey( "ProportionalBaseWidth" ) && baseSettings->FindKey( "ProportionalBaseHeight" ) )
	{
		g_pSurface->SetProportionalBase( baseSettings->GetFloat( "ProportionalBaseWidth", 640 ),
			baseSettings->GetFloat( "ProportionalBaseHeight", 480 ) );
	}
	if ( baseSettings->FindKey( "ProportionalBaseWidthHD" ) && baseSettings->FindKey( "ProportionalBaseHeightHD" ) )
	{
		g_pSurface->SetHDProportionalBase( baseSettings->GetFloat( "ProportionalBaseWidthHD", 1280 ),
			baseSettings->GetFloat( "ProportionalBaseHeightHD", 720 ) );
	}

	LoadFonts();
	LoadBorders();
}

void CScheme::LoadFonts()
{
	for ( KeyValues *kv = data->FindKey( "CustomFontFiles", true )->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		const char *fontFile = kv->GetString();
		if ( fontFile && fontFile[0] )
			g_pSurface->AddCustomFontFile( fontFile );
	}

	int screenWide, screenTall;
	g_pSurface->GetScreenSize( screenWide, screenTall );

	for ( KeyValues *kv = data->FindKey( "Fonts", true )->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		for ( int i = 0; i < 3; ++i )
		{
			bool bProportionalFont = ( i > 0 );
			bool bHDProportionalFont = ( i == 2 );

			const char *fontName = GetMungedFontName( kv->GetName(), tag, bProportionalFont, bHDProportionalFont );
			HFont font = g_pSurface->CreateFont();

			for ( KeyValues *fontdata = kv->GetFirstSubKey(); fontdata; fontdata = fontdata->GetNextKey() )
			{
				int fontYResMin = 0, fontYResMax = 0;
				sscanf( fontdata->GetString( "yres" ), "%d %d", &fontYResMin, &fontYResMax );
				if ( fontYResMin )
				{
					if ( !fontYResMax )
						fontYResMax = fontYResMin;
					if ( screenTall < fontYResMin || screenTall > fontYResMax )
						continue;
				}

				int flags = ISurface::FONTFLAG_NONE;
				if ( fontdata->GetInt( "italic" ) )
					flags |= ISurface::FONTFLAG_ITALIC;
				if ( fontdata->GetInt( "underline" ) )
					flags |= ISurface::FONTFLAG_UNDERLINE;
				if ( fontdata->GetInt( "strikeout" ) )
					flags |= ISurface::FONTFLAG_STRIKEOUT;
				if ( fontdata->GetInt( "symbol" ) )
					flags |= ISurface::FONTFLAG_SYMBOL;
				if ( fontdata->GetInt( "antialias" ) && g_pSurface->SupportsFeature( ISurface::ANTIALIASED_FONTS ) )
					flags |= ISurface::FONTFLAG_ANTIALIAS;
				if ( fontdata->GetInt( "dropshadow" ) && g_pSurface->SupportsFeature( ISurface::DROPSHADOW_FONTS ) )
					flags |= ISurface::FONTFLAG_DROPSHADOW;
				if ( fontdata->GetInt( "rotary" ) )
					flags |= ISurface::FONTFLAG_ROTARY;
				if ( fontdata->GetInt( "additive" ) )
					flags |= ISurface::FONTFLAG_ADDITIVE;

				int tall = fontdata->GetInt( "tall" );
				int blur = fontdata->GetInt( "blur" );
				int scanlines = fontdata->GetInt( "scanlines" );

				if ( !fontYResMin && !fontYResMax && bProportionalFont )
				{
					if ( bHDProportionalFont )
					{
						tall = g_Scheme.GetHDProportionalScaledValue( tall );
						blur = g_Scheme.GetHDProportionalScaledValue( blur );
						scanlines = g_Scheme.GetHDProportionalScaledValue( scanlines );
					}
					else
					{
						tall = g_Scheme.GetProportionalScaledValue( tall );
						blur = g_Scheme.GetProportionalScaledValue( blur );
						scanlines = g_Scheme.GetProportionalScaledValue( scanlines );
					}
				}

				if ( tall > 128 )
					tall = 128;
				if ( !( flags & ISurface::FONTFLAG_SYMBOL ) )
					tall = GetAdjustedFontHeightForCurrentLanguage( tall );

				g_pSurface->AddGlyphSetToFont( font, fontdata->GetString( "name" ), tall,
					fontdata->GetInt( "weight" ), blur, scanlines, flags, 0, 0xffff );

				int i = _fontAliases.AddToTail();
				strncpy( _fontAliases[i]._fontName, fontName, sizeof( _fontAliases[i]._fontName ) );
				_fontAliases[i]._font = font;
			}
		}
	}
}

void CScheme::LoadBorders()
{
	_borders = data->FindKey( "Borders", true );
	for ( KeyValues *kv = _borders->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		if ( kv->GetDataType() == KeyValues::TYPE_STRING )
			continue;

		int i = m_BorderList.AddToTail();
		Border *border = new Border;
		border->SetName( kv->GetName() );
		border->ApplySchemeSettings( this, kv );

		m_BorderList[i].border = border;
		m_BorderList[i].bSharedBorder = false;
		m_BorderList[i].borderSymbol = kv->GetNameSymbol();
	}

	// Resolve aliases after the concrete borders have been created.
	for ( KeyValues *kv = _borders->GetFirstSubKey(); kv; kv = kv->GetNextKey() )
	{
		if ( kv->GetDataType() == KeyValues::TYPE_STRING )
		{
			Border *border = (Border *)GetBorder( kv->GetString() );
			const char *str = kv->GetName();
			int i = m_BorderList.AddToTail();
			m_BorderList[i].border = border;
			m_BorderList[i].bSharedBorder = true;
			m_BorderList[i].borderSymbol = kv->GetNameSymbol();
		}
	}
	_baseBorder = GetBorder( "BaseBorder" );
}

void CSchemeManager::ReloadSchemes()
{
	int count = _scheme.Count();
	Shutdown( false );
	for ( int i = 1; i < count; ++i )
		LoadSchemeFromFile( _scheme[i]->GetFileName(), _scheme[i]->GetName() );
}

void CScheme::Shutdown( bool full )
{
	for ( int i = 0; i < m_BorderList.Count(); ++i )
	{
		if ( !m_BorderList[i].bSharedBorder )
		{
			Border *border = m_BorderList[i].border;
			delete border;
		}
	}
	_baseBorder = NULL;
	m_BorderList.RemoveAll();
	_borders = NULL;

	if ( full && data )
	{
		data->deleteThis();
		data = NULL;
	}
}

HScheme CSchemeManager::GetDefaultScheme()
{
	return 1;
}

HScheme CSchemeManager::GetScheme( const char *tag )
{
	for ( int i = 1; i < _scheme.Count(); ++i )
	{
		if ( !stricmp( tag, _scheme[i]->GetName() ) )
			return i;
	}
	return 1;
}

float CSchemeManager::GetProportionalScale()
{
	int wide, tall;
	g_pSurface->GetScreenSize( wide, tall );
	int proH, proW;
	g_pSurface->GetProportionalBase( proW, proH );
	double scale = (double)tall / (double)proH;

	return scale;
}

int CSchemeManager::GetProportionalScaledValue( int normalizedValue )
{
	int wide, tall;
	g_pSurface->GetScreenSize( wide, tall );
	int proH, proW;
	g_pSurface->GetProportionalBase( proW, proH );
	double scale = (double)tall / (double)proH;

	return (int)( normalizedValue * scale );
}

int CSchemeManager::GetHDProportionalScaledValue( int normalizedValue )
{
	int wide, tall;
	g_pSurface->GetScreenSize( wide, tall );
	int proH, proW;
	g_pSurface->GetHDProportionalBase( proW, proH );
	double scale = (double)tall / (double)proH;

	return (int)( normalizedValue * scale );
}

int CSchemeManager::GetProportionalNormalizedValue( int scaledValue )
{
	int wide, tall;
	g_pSurface->GetScreenSize( wide, tall );
	int proH, proW;
	g_pSurface->GetProportionalBase( proW, proH );
	float scale = (float)tall / (float)proH;

	return (int)( scaledValue / scale );
}

int CSchemeManager::GetHDProportionalNormalizedValue( int scaledValue )
{
	int wide, tall;
	g_pSurface->GetScreenSize( wide, tall );
	int proH, proW;
	g_pSurface->GetHDProportionalBase( proW, proH );
	float scale = (float)tall / (float)proH;

	return (int)( scaledValue / scale );
}

const char *CScheme::GetResourceString( const char *stringName )
{
	return baseSettings->GetString( stringName );
}

IImage *CSchemeManager::GetImage( const char *imageName, bool hardwareFiltered )
{
	CachedBitmapHandle_t searchBitmap;
	searchBitmap.bitmap = NULL;
	s_pszSearchString = imageName;
	int i = m_Bitmaps.Find( searchBitmap );
	if ( m_Bitmaps.IsValidIndex( i ) )
		return m_Bitmaps[i].bitmap;

	CachedBitmapHandle_t bitmap = { new Bitmap( imageName, hardwareFiltered ) };
	m_Bitmaps.Insert( bitmap );
	return bitmap.bitmap;
}

HTexture CSchemeManager::GetImageID( const char *imageName, bool hardwareFiltered )
{
	return ((Bitmap *)GetImage( imageName, hardwareFiltered ))->GetID();
}

IBorder *CScheme::GetBorder( const char *borderName )
{
	int symbol = g_pKeyValues->GetSymbolForString( borderName );
	for ( int i = 0; i < m_BorderList.Count(); ++i )
	{
		if ( m_BorderList[i].borderSymbol == symbol )
			return m_BorderList[i].border;
	}
	return _baseBorder;
}

HFont CScheme::FindFontInAliasList( const char *fontName )
{
	for ( int i = _fontAliases.Count(); --i >= 0; )
	{
		const char *name = _fontAliases[i]._fontName;
		if ( !strnicmp( fontName, name, sizeof( _fontAliases[i]._fontName ) ) )
			return _fontAliases[i]._font;
	}
	return INVALID_FONT;
}

HFont CScheme::GetFont( const char *fontName, bool proportional )
{
	return FindFontInAliasList( GetMungedFontName( fontName, tag, proportional, false ) );
}

HFont CScheme::GetFontEx( const char *fontName, bool proportional, bool hdProportional )
{
	return FindFontInAliasList( GetMungedFontName( fontName, tag, proportional, hdProportional ) );
}

const char *CScheme::GetMungedFontName( const char *fontName, const char *scheme, bool proportional, bool bHDProportional )
{
	const char *pszId = bHDProportional ? "hdp" : ( proportional ? "p" : "no" );

	static char mungeBuffer[64];
	if ( scheme )
		snprintf( mungeBuffer, sizeof( mungeBuffer ), "%s%s-%s", fontName, scheme, pszId );
	else
		snprintf( mungeBuffer, sizeof( mungeBuffer ), "%s-%s", fontName, pszId );
	return mungeBuffer;
}

Color CScheme::GetColor( const char *colorName, Color defaultColor )
{
	// The original expects complete RGBA strings, even on the three-field path.
	KeyValues *data = colors;
	const char *colStr = data->GetString( colorName, NULL );
	if ( colStr )
	{
		int r, g, b, a;
		sscanf( colStr, "%d %d %d %d", &r, &g, &b, &a );
		return Color( r, g, b, a );
	}

	data = baseSettings;
	colStr = data->GetString( colorName, NULL );
	if ( colStr )
	{
		int r, g, b, a;
		int res = sscanf( colStr, "%d %d %d %d", &r, &g, &b, &a );
		if ( res < 3 )
		{
			char colorName[64];
			strncpy( colorName, colStr, sizeof( colorName ) - 1 );
			colorName[sizeof( colorName ) - 1] = 0;
			return GetColor( colStr, defaultColor );
		}
		return Color( r, g, b, a );
	}

	int r, g, b, a;
	int res = sscanf( colorName, "%d %d %d %d", &r, &g, &b, &a );
	if ( res >= 3 )
		return Color( r, g, b, a );
	return defaultColor;
}

int CScheme::GetAdjustedFontHeightForCurrentLanguage( int tall )
{
	char language[64];
	language[0] = 0;
	const char *pchLang = g_pSurface->GetLanguage();
	if ( pchLang && pchLang[0] )
		strncpy( language, pchLang, sizeof( language ) );

	if ( language[0] || g_pSystem->GetRegistryString( "HKEY_CURRENT_USER\\Software\\Valve\\Steam\\Language", language, sizeof( language ) - 1 ) )
	{
		if ( ( !stricmp( language, "korean" ) ||
			!stricmp( language, "tchinese" ) ||
			!stricmp( language, "schinese" ) ||
			!stricmp( language, "thai" ) ) && tall < 13 )
		{
			return 13;
		}

		if ( !stricmp( language, "russian" ) && tall > 12 )
			return max( 12, (int)( tall * 0.9 ) );
	}
	return tall;
}
