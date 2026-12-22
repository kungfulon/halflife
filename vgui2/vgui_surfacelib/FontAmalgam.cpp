#include "vgui/VGUI.h"
#include <string.h>
#include "minmax.h"
#include "vgui_surfacelib/FontAmalgam.h"

CFontAmalgam::CFontAmalgam( void )
{
	m_Fonts.EnsureCapacity( 4 );
	m_iMaxHeight = 0;
	m_iMaxWidth = 0;
}

CFontAmalgam::~CFontAmalgam( void )
{
}

const char *CFontAmalgam::Name( void )
{
	return m_szName;
}

void CFontAmalgam::SetName( const char *name )
{
	strncpy( m_szName, name, sizeof( m_szName ) - 1 );
	m_szName[sizeof( m_szName ) - 1] = 0;
}

void CFontAmalgam::AddFont( CLinuxFont *font, int lowRange, int highRange )
{
	int i = m_Fonts.AddToTail();
	m_Fonts[i].font = font;
	m_Fonts[i].lowRange = lowRange;
	m_Fonts[i].highRange = highRange;
	m_iMaxHeight = max( m_iMaxHeight, font->GetHeight() );
	m_iMaxWidth = max( m_iMaxWidth, font->GetMaxCharWidth() );
}

CLinuxFont *CFontAmalgam::GetFontForChar( int ch )
{
	for ( int i = 0; i < m_Fonts.Count(); ++i )
	{
		if ( ch >= m_Fonts[i].lowRange && ch <= m_Fonts[i].highRange && m_Fonts[i].font->HasChar( ch ) )
			return m_Fonts[i].font;
	}
	return NULL;
}

int CFontAmalgam::GetFontHeight( void )
{
	return m_Fonts.Count() ? m_Fonts[0].font->GetHeight() : m_iMaxHeight;
}

int CFontAmalgam::GetFontBlur( void )
{
	return m_Fonts.Count() ? m_Fonts[0].font->GetBlur() : 0;
}

bool CFontAmalgam::IsAdditive( void )
{
	return m_Fonts.Count() ? m_Fonts[0].font->IsAdditive() : false;
}

int CFontAmalgam::GetFontMaxWidth( void )
{
	return m_iMaxWidth;
}

const char *CFontAmalgam::GetFontName( int i )
{
	return m_Fonts[i].font->GetName();
}

int CFontAmalgam::GetFlags( int i )
{
	return m_Fonts[i].font ? m_Fonts[i].font->GetFlags() : 0;
}

int CFontAmalgam::GetCount( void )
{
	return m_Fonts.Count();
}

bool CFontAmalgam::GetUnderlined( void )
{
	return m_Fonts.Count() ? m_Fonts[0].font->GetUnderlined() : false;
}

void CFontAmalgam::RemoveAll( void )
{
	m_Fonts.RemoveAll();
}
