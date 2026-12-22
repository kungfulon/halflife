/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
//
// saytext.cpp
//
// implementation of CHudSayText class
//

#include <algorithm>
#include <wchar.h>
#include <wctype.h>
#include "steam/isteamfriends.h"
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

#include <string.h>
#include <stdio.h>
#include <malloc.h> // _alloca

#include "game_controls/iviewport.h"
#include "vgui/ILocalize.h"
#include "vgui_controls/Controls.h"
#include "UtlVector.h"
#include "shared_util.h"

extern float *GetClientColor( int clientIndex );

#define MAX_LINES	5
#define MAX_CHARS_PER_LINE	256  /* it can be less than this, depending on char size */

// allow 20 pixels on either side of the text
#define MAX_LINE_WIDTH  ( ScreenWidth - 40 )
#define LINE_START  10

extern float g_LocationColor[3];

enum TextColor
{
	COLOR_MIN,
	COLOR_NORMAL,
	COLOR_USEOLDCOLORS,
	COLOR_PLAYERNAME,
	COLOR_LOCATION,
	COLOR_MAX
};

float *GetTextColor( TextColor colorNum, int clientIndex )
{
	switch ( colorNum )
	{
	case COLOR_PLAYERNAME:
		return GetClientColor( clientIndex );
	case COLOR_LOCATION:
		return g_LocationColor;
	default:
		return NULL;
	}
}

struct TextRange
{
	int start;
	int end;
	float *color;
};

class SayTextLine
{
public:
	SayTextLine();

	void SetText( wchar_t *buf, int clientIndex );
	void Colorize();
	wchar_t *GetText() { return m_line; }
	void Clear();
	void Draw( int x, int y, float r, float g, float b );
	SayTextLine &operator=( const SayTextLine &other );

private:
	wchar_t m_line[MAX_CHARS_PER_LINE];
	CUtlVector<TextRange> m_textRanges;
	int m_clientIndex;
	float *m_teamColor;
};

SayTextLine::SayTextLine()
{
	Clear();
}

void SayTextLine::SetText( wchar_t *buf, int clientIndex )
{
	Clear();
	if ( !buf )
		return;

	wcsncpy( m_line, buf, MAX_CHARS_PER_LINE );
	m_line[MAX_CHARS_PER_LINE - 1] = 0;
	m_clientIndex = clientIndex;
	m_teamColor = NULL;

	if ( clientIndex <= 0 )
	{
		TextRange range;
		range.start = 0;
		range.end = wcslen( m_line );
		range.color = NULL;
		m_textRanges.AddToTail( range );
	}
	else
	{
		gEngfuncs.pfnGetPlayerInfo( clientIndex, &g_PlayerInfoList[clientIndex] );
		m_teamColor = GetTextColor( COLOR_PLAYERNAME, clientIndex );
		Colorize();
	}
}

void SayTextLine::Colorize()
{
	m_textRanges.RemoveAll();

	wchar_t *txt = m_line;
	int lineLen = wcslen( m_line );
	if ( *txt == COLOR_PLAYERNAME || *txt == COLOR_LOCATION || *txt == COLOR_NORMAL )
	{
		while ( txt && *txt )
		{
			TextRange range;
			switch ( *txt )
			{
			case COLOR_NORMAL:
			case COLOR_PLAYERNAME:
			case COLOR_LOCATION:
			{
				range.start = txt - m_line + 1;
				if ( *txt == COLOR_PLAYERNAME )
					range.color = m_teamColor;
				else
					range.color = GetTextColor( (TextColor)*txt, m_clientIndex );
				range.end = lineLen;

				int count = m_textRanges.Count();
				if ( count )
					m_textRanges[count - 1].end = range.start - 1;

				m_textRanges.AddToTail( range );
				++txt;
				continue;
			}
			}
			++txt;
		}
	}
	else if ( *txt == COLOR_USEOLDCOLORS )
	{
		const char *pName = g_PlayerInfoList[m_clientIndex].name;
		wchar_t wName[128];
		vgui2::localize()->ConvertANSIToUnicode( pName, wName, sizeof wName );

		if ( pName )
		{
			const wchar_t *nameInString = wcsstr( m_line, wName );
			if ( nameInString )
			{
				TextRange range;
				range.start = 1;
				range.end = nameInString - m_line + wcslen( wName );
				range.color = GetClientColor( m_clientIndex );
				m_textRanges.AddToTail( range );

				range.start = range.end;
				range.end = wcslen( m_line );
				range.color = NULL;
				m_textRanges.AddToTail( range );
			}
		}
	}

	if ( !m_textRanges.Count() )
	{
		TextRange range;
		range.start = 0;
		range.end = wcslen( m_line );
		range.color = NULL;
		m_textRanges.AddToTail( range );
	}
}

void SayTextLine::Clear()
{
	m_line[0] = 0;
	m_textRanges.RemoveAll();
}

void SayTextLine::Draw( int x, int y, float r, float g, float b )
{
	if ( !m_textRanges.Count() )
	{
		gHUD.m_VGUI2Print.DrawVGUI2String( m_line, x, y, r, g, b );
		return;
	}

	for ( int rangeIndex = 0; rangeIndex < m_textRanges.Count(); rangeIndex++ )
	{
		TextRange &range = m_textRanges[rangeIndex];
		if ( range.color )
		{
			wchar_t ch = m_line[range.end];
			m_line[range.end] = 0;
			x = gHUD.m_VGUI2Print.DrawVGUI2String( m_line + range.start, x, y, range.color[0], range.color[1], range.color[2] );
			m_line[range.end] = ch;
		}
		else
		{
			wchar_t ch = m_line[range.end];
			m_line[range.end] = 0;
			x = gHUD.m_VGUI2Print.DrawVGUI2String( m_line + range.start, x, y, r, g, b );
			m_line[range.end] = ch;
		}
	}
}

SayTextLine &SayTextLine::operator=( const SayTextLine &other )
{
	memcpy( m_line, other.m_line, sizeof m_line );

	m_textRanges.RemoveAll();
	for ( int i = 0; i < other.m_textRanges.Count(); i++ )
		m_textRanges.AddToTail( other.m_textRanges[i] );

	return *this;
}

static SayTextLine g_sayTextLine[MAX_LINES + 1];
static float flScrollTime = 0;
static int Y_START = 0;
static int line_height = 0;

DECLARE_MESSAGE( m_SayText, SayText );
DECLARE_MESSAGE( m_SayText, SendAudio );

void HudSayTextToggle()
{
	if ( gHUD.m_SayText.m_HUD_saytext->value )
		gEngfuncs.Cvar_SetValue( "hud_saytext_internal", 0 );
	else
		gEngfuncs.Cvar_SetValue( "hud_saytext_internal", 1 );
}

int CHudSayText::Init( void )
{
	gHUD.AddHudElem( this );
	HOOK_MESSAGE( SayText );
	HOOK_MESSAGE( SendAudio );
	InitHUDData();

	gEngfuncs.pfnAddCommand( "hud_saytext", HudSayTextToggle );
	m_HUD_saytext = gEngfuncs.pfnRegisterVariable( "hud_saytext_internal", "1", FCVAR_ARCHIVE );
	m_HUD_saytext_time = gEngfuncs.pfnRegisterVariable( "hud_saytext_time", "5", 0 );
	m_iFlags |= HUD_INTERMISSION;
	return 1;
}

void CHudSayText::InitHUDData( void )
{
	for ( int i = 0; i <= MAX_LINES; i++ )
		g_sayTextLine[i].Clear();
}

int CHudSayText::VidInit( void )
{
	return 1;
}

int ScrollTextUp( void )
{
	if ( *g_sayTextLine[0].GetText() )
	{
		char buf[512];
		vgui2::localize()->ConvertUnicodeToANSI( g_sayTextLine[0].GetText(), buf, sizeof buf );
		strncat( buf, "\n", 1 );

		char *from = buf;
		char *to = buf;
		while ( *from )
		{
			if ( (unsigned char)*from > COLOR_MAX )
				*to++ = *from;
			from++;
		}
		*to = 0;
		ConsolePrint( buf );
	}

	g_sayTextLine[MAX_LINES].Clear();
	for ( int i = 0; i < MAX_LINES - 1; i++ )
		g_sayTextLine[i] = g_sayTextLine[i + 1];
	g_sayTextLine[MAX_LINES - 1].Clear();

	if ( *g_sayTextLine[0].GetText() == L' ' )
	{
		*g_sayTextLine[0].GetText() = COLOR_USEOLDCOLORS;
		return 1 + ScrollTextUp();
	}
	return 1;
}

int CHudSayText::Draw( float flTime )
{
	int y = Y_START;

	if ( (gViewPortInterface && !gViewPortInterface->AllowedToPrintText()) || !m_HUD_saytext->value )
		return 1;

	flScrollTime = std::min( flScrollTime, flTime + m_HUD_saytext_time->value );
	if ( flScrollTime <= flTime )
	{
		if ( *g_sayTextLine[0].GetText() )
		{
			flScrollTime = flTime + m_HUD_saytext_time->value;
			ScrollTextUp();
		}
		else
			m_iFlags &= ~HUD_ACTIVE;
	}

	DrawConsoleString( LINE_START, y, "" );
	char *colour = CVAR_GET_STRING( "con_color" );
	int r, g, b;
	float fR, fG, fB;
	sscanf( colour, "%i %i %i", &r, &g, &b );
	fR = r / 255.0f;
	fG = g / 255.0f;
	fB = b / 255.0f;

	for ( int i = 0; i < MAX_LINES; i++ )
	{
		if ( *g_sayTextLine[i].GetText() )
			g_sayTextLine[i].Draw( LINE_START, y, fR, fG, fB );
		y += line_height;
	}
	return 1;
}

int CHudSayText::MsgFunc_SayText( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );

	int client_index = READ_BYTE();
	static char szMsg[1024];
	char *pchInputString = READ_STRING();
	safe_strcpy( szMsg, pchInputString, sizeof szMsg );

	char *formatStr = szMsg;

	// Only escaped percent signs and the four string arguments are supported.
	int nFormatters = 0;
	for ( char *str = formatStr; *str; ++str )
	{
		if ( *str == '%' && str[1] == '%' )
		{
			++str;
			continue;
		}

		if ( *str == '%' )
		{
			if ( nFormatters < 4 && str[1] == 's' )
			{
				++nFormatters;
			}
			else
			{
				*str = ' ';
			}
		}
	}

	char *sstr1 = READ_STRING();
	if ( *sstr1 )
	{
		sstr1 = CloneString( sstr1 );
	}
	else
	{
		sstr1 = CloneString( client_index > 0 ? g_PlayerInfoList[client_index].name : "" );
	}
	char *sstr2 = CloneString( READ_STRING() );
	char *sstr3 = CloneString( READ_STRING() );
	char *sstr4 = READ_STRING();

	SayTextPrint( formatStr, iSize - 1, client_index, sstr1, sstr2, sstr3, sstr4 );
	delete [] sstr1;
	delete [] sstr2;
	delete [] sstr3;
	return 1;
}

int CHudSayText::GetTextPrintY()
{
	int iRetVal = ScreenHeight - (int)(gHUD.m_iFontHeight * 2.75);

	if ( g_iUser1 || gEngfuncs.IsSpectateOnly() )
		iRetVal = ScreenHeight - gViewPortInterface->GetSpectatorBottomBarHeight() - 4;

	iRetVal -= MAX_LINES * line_height + (int)(line_height * 0.5);
	return iRetVal;
}

void CHudSayText::SayTextPrint( const char *pszBuf, int iBufSize, int clientIndex,
	char *sstr1, char *sstr2, char *sstr3, char *sstr4 )
{
	if ( gViewPortInterface && !gViewPortInterface->AllowedToPrintText() )
		return;

	if ( clientIndex > 0 )
	{
		if ( clientIndex <= MAX_PLAYERS )
			gEngfuncs.pfnGetPlayerInfo( clientIndex, &g_PlayerInfoList[clientIndex] );
	}

	if ( SteamFriends() && clientIndex > 0 && clientIndex <= MAX_PLAYERS )
	{
		EFriendRelationship eFR = SteamFriends()->GetFriendRelationship( g_PlayerInfoList[clientIndex].m_nSteamID );
		if ( eFR == k_EFriendRelationshipBlocked || eFR == k_EFriendRelationshipIgnored || eFR == k_EFriendRelationshipIgnoredFriend )
			return;
	}

	int lineNum;
	for ( lineNum = 0; lineNum < MAX_LINES; lineNum++ )
	{
		if ( !*g_sayTextLine[lineNum].GetText() )
			break;
	}

	if ( lineNum == MAX_LINES )
	{
		ScrollTextUp();
		lineNum = MAX_LINES - 1;
	}

	wchar_t finalBuffer[MAX_CHARS_PER_LINE] = { 0 };
	const char *localized = pszBuf;

	// Strip trailing line breaks before looking up the message.
	char buf[512] = { 0 };
	int len;
	while ( (len = strlen( localized )) > 0 )
	{
		if ( localized[len - 1] != '\r' && localized[len - 1] != '\n' )
			break;
		strncpy( buf, localized, sizeof buf );
		buf[len - 1] = 0;
		localized = buf;
	}

	wchar_t *msg = vgui2::localize()->Find( localized );
	wchar_t temp[MAX_CHARS_PER_LINE] = { 0 };
	wchar_t out[MAX_CHARS_PER_LINE] = { 0 };
	if ( !msg )
	{
		vgui2::localize()->ConvertANSIToUnicode( localized, temp, sizeof temp );

		wchar_t *wsz = temp;
		wchar_t locTerm[128] = { 0 };
		bool inword = false;
		int charsLeft = wcslen( wsz );
		wchar_t *wordPtr = NULL;
		int outPos = 0;

		while ( *wsz )
		{
			if ( outPos >= MAX_CHARS_PER_LINE )
				break;

			if ( inword )
			{
				wchar_t ch = *wsz;
				if ( iswspace( ch ) || charsLeft == 1 )
				{
					int wordLen = wsz - wordPtr;
					wcsncpy( locTerm, wordPtr, wordLen + 1 );
					if ( charsLeft == 1 )
						locTerm[wordLen + 1] = 0;
					else
						locTerm[wordLen] = 0;

					char buf[128];
					vgui2::localize()->ConvertUnicodeToANSI( locTerm, buf, sizeof buf );
					wchar_t *localizedTerm = vgui2::localize()->Find( buf );
					if ( !localizedTerm )
						localizedTerm = locTerm;

					int num = std::min<int>( MAX_CHARS_PER_LINE - outPos, wcslen( localizedTerm ) );
					wcsncpy( out + outPos, localizedTerm, num );
					outPos += num;
					if ( charsLeft > 1 )
					{
						if ( outPos < MAX_CHARS_PER_LINE )
							out[outPos++] = ch;
					}
					inword = false;
				}
			}
			else if ( *wsz == L'#' )
			{
				wordPtr = wsz;
				inword = true;
			}
			else
			{
				out[outPos++] = *wsz;
			}
			wsz++;
			charsLeft--;
		}

		if ( outPos < MAX_CHARS_PER_LINE )
			out[outPos] = 0;
		else
			out[MAX_CHARS_PER_LINE - 1] = 0;
		msg = out;
	}

	if ( msg )
	{
		static wchar_t wstr[4][MAX_CHARS_PER_LINE];
		wchar_t *w[4];
		char *sptrs[4] = { sstr1, sstr2, sstr3, sstr4 };
		memset( w, 0, sizeof w );

		int j;
		for ( j = 0; j < 4; ++j )
		{
			if ( sptrs[j][0] == '#' )
				w[j] = vgui2::localize()->Find( sptrs[j] );
			if ( !w[j] )
			{
				vgui2::localize()->ConvertANSIToUnicode( sptrs[j], wstr[j], sizeof wstr[j] );
				w[j] = wstr[j];
			}
		}

		const wchar_t *test = wcsstr( msg, L"%s" );
		if ( test && ( test[2] >= L'0' && test[2] <= L'9' ) )
		{
			vgui2::localize()->ConstructString( finalBuffer, sizeof finalBuffer, msg, 4, w[0], w[1], w[2], w[3] );
		}
		else
		{
			for ( wchar_t *wsz = msg; *wsz; ++wsz )
			{
				if ( *wsz == L'%' )
				{
					if ( towlower( wsz[1] ) == L's' )
					{
						wsz[1] = L'S';
					}
					else if ( wsz[1] == L'.' && ( wsz[2] >= L'0' && wsz[2] <= L'9' ) &&
					towlower( wsz[3] ) == L's' )
					{
						wsz[3] = L'S';
					}
					else if ( wsz[1] == L'.' && ( wsz[2] >= L'0' && wsz[2] <= L'9' ) &&
					( wsz[3] >= L'0' && wsz[3] <= L'9' ) && towlower( wsz[4] ) == L's' )
					{
						wsz[4] = L'S';
					}
				}
			}

			swprintf( finalBuffer, MAX_CHARS_PER_LINE, msg, w[0], w[1], w[2], w[3] );
		}
	}

	g_sayTextLine[lineNum].SetText( finalBuffer, clientIndex );
	EnsureTextFitsInOneLineAndWrapIfHaveTo( lineNum );
	if ( lineNum == 0 )
		flScrollTime = gHUD.m_flTime + m_HUD_saytext_time->value;

	m_iFlags |= HUD_ACTIVE;
	Y_START = GetTextPrintY();
}

void CHudSayText :: EnsureTextFitsInOneLineAndWrapIfHaveTo( int line )
{
	int line_width = 0;
	gHUD.m_VGUI2Print.GetStringSize( g_sayTextLine[line].GetText(), &line_width, &line_height );

	if ( (line_width + LINE_START) > MAX_LINE_WIDTH )
	{ // string is too long to fit on line
		// scan the string until we find what word is too long,  and wrap the end of the sentence after the word
		int length = LINE_START;
		int tmp_len = 0;
		wchar_t *last_break = NULL;
		for ( wchar_t *x = g_sayTextLine[line].GetText(); *x != 0; x++ )
		{
			wchar_t buf[2];
			buf[1] = 0;

			if ( *x == ' ' && x != g_sayTextLine[line].GetText() )  // store each line break,  except for the very first character
				last_break = x;

			buf[0] = *x;  // get the length of the current character
			gHUD.m_VGUI2Print.GetStringSize( buf, &tmp_len, &line_height );
			length += tmp_len;

			if ( length > MAX_LINE_WIDTH )
			{  // needs to be broken up
				if ( !last_break )
					last_break = x-1;

				x = last_break;
				g_sayTextLine[line].Colorize();

				// find an empty string slot
				int j;
				do 
				{
					for ( j = 0; j < MAX_LINES; j++ )
					{
						if ( ! *g_sayTextLine[j].GetText() )
							break;
					}
					if ( j == MAX_LINES )
					{
						// need to make more room to display text, scroll stuff up then fix the pointers
						int linesmoved = ScrollTextUp();
						line -= linesmoved;
						// The original uses the size of the text pointer here.
						last_break = last_break - (sizeof(g_sayTextLine[0].GetText()) * linesmoved);
					}
				}
				while ( j == MAX_LINES );

				// copy remaining string into next buffer,  making sure it starts with a space character
				if ( *last_break == L' ' )
				{
					int linelen = wcslen(g_sayTextLine[j].GetText());
					int remaininglen = wcslen(last_break);

					if ( (linelen - remaininglen) <= MAX_CHARS_PER_LINE )
					{
						wcsncat( g_sayTextLine[j].GetText(), last_break, MAX_CHARS_PER_LINE );
						g_sayTextLine[j].GetText()[MAX_CHARS_PER_LINE - 1] = 0;
						g_sayTextLine[j].Colorize();
					}
				}
				else
				{
					if ( (wcslen(g_sayTextLine[j].GetText()) - wcslen(last_break) - 2) < MAX_CHARS_PER_LINE )
					{
						wcsncat( g_sayTextLine[j].GetText(), L" ", MAX_CHARS_PER_LINE );
						wcsncat( g_sayTextLine[j].GetText(), last_break, MAX_CHARS_PER_LINE );
						g_sayTextLine[j].GetText()[MAX_CHARS_PER_LINE - 1] = 0;
						g_sayTextLine[j].Colorize();
					}
				}

				*last_break = 0; // cut off the last string

				EnsureTextFitsInOneLineAndWrapIfHaveTo( j );
				break;
			}
		}
	}
}

void CHudSayText::FindAudMessage( const char *pszBuf, int iBufSize, int pitch )
{
	char szSentence[32];
	strcpy( szSentence, "misc/talk.wav" );
	char *szSentencePtr = (char *)strstr( pszBuf, "%!" );
	if ( szSentencePtr )
	{
		char *szEndPtr = szSentencePtr + 1;
		char *szSetPtr = szSentence;
		int i;
		for ( i = 0; i < sizeof(szSentence) - 1; ++i )
		{
			if ( szEndPtr[i] < 32 || szEndPtr[i] > 122 )
				break;
			szSetPtr[i] = szEndPtr[i];
		}
		szSetPtr[i] = 0;
		strcpy( szSentencePtr, szEndPtr + i );
		PlaySoundAtPitch( szSentence, 1.0f, pitch );
	}
	else
		PlaySoundVoice( (char *)pszBuf, 1.0f, pitch );
}

int CHudSayText::MsgFunc_SendAudio( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int client_index = READ_BYTE();
	char *soundname = READ_STRING();
	int pitch = READ_SHORT();

	FindAudMessage( soundname, iSize - 1, pitch );
	g_PlayerExtraInfo[client_index].radarflashon = TRUE;
	g_PlayerExtraInfo[client_index].radarflash = gHUD.m_flTime;
	g_PlayerExtraInfo[client_index].radarflashes = 22;
	return 1;
}
