#include "steam/isteamfriends.h"
#include "../common/compiler.h"
#include "CreateMultiplayerGameGameplayPage.h"
#include "ScriptObject.h"
#include "PanelListPanel.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "frog_utf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/stricmp.h"
#include <time.h>
#include <wchar.h>

using namespace vgui2;

class CServerDescription : public CDescription
{
public:
	CServerDescription( CPanelListPanel *panel );
	virtual void WriteScriptHeader( FileHandle_t fp );
	virtual void WriteFileHeader( FileHandle_t fp );
};

CCreateMultiplayerGameGameplayPage::CCreateMultiplayerGameGameplayPage( Panel *parent, const char *name )
	: PropertyPage( parent, name, true )
{
	m_pOptionsList = new CPanelListPanel( this, "GameOptions", false );
	m_pDescription = new CServerDescription( m_pOptionsList );
	m_pDescription->InitFromFile( "settings.scr" );
	m_pList = NULL;
	LoadControlSettings( "Resource/CreateMultiplayerGameGameplayPage.res", NULL );
	LoadGameOptionsList();
}

CCreateMultiplayerGameGameplayPage::~CCreateMultiplayerGameGameplayPage()
{
}

int CCreateMultiplayerGameGameplayPage::GetMaxPlayers() { return atoi( GetValue( "maxplayers", "32" ) ); }

const char *CCreateMultiplayerGameGameplayPage::GetPassword() { return GetValue( "sv_password", "" ); }

const char *CCreateMultiplayerGameGameplayPage::GetHostName() { return GetValue( "hostname", "Half-Life" ); }

const char *CCreateMultiplayerGameGameplayPage::GetValue( const char *cvarName, const char *defaultValue )
{
	for ( mpcontrol_t *mp = m_pList; mp; mp = mp->next )
	{
		Panel *control = mp->pControl;
		switch ( control ? stricmp( mp->GetName(), cvarName ) : -1 )
		{
		case 0:
			KeyValues *data = new KeyValues( "GetText" );
			static char buf[128];
			if ( !control->RequestInfo( data ) )
			{
				strncpy( buf, defaultValue, sizeof( buf ) - 1 );
			}
			else
			{
				strncpy( buf, data->GetString( "text", defaultValue ), sizeof( buf ) - 1 );
			}
			buf[127] = 0;
			data->deleteThis();
			return buf;
		}
	}
	return defaultValue;
}

void CCreateMultiplayerGameGameplayPage::OnApplyChanges()
{
	GatherCurrentValues();
	if ( m_pDescription )
	{
		m_pDescription->WriteToConfig();
		FileHandle_t fp = filesystem()->Open( "settings.scr", "wb", NULL );
		if ( fp )
		{
			m_pDescription->WriteToScriptFile( fp );
			filesystem()->Close( fp );
		}
	}
}

static void SanitizeToAscii( char *_dst, size_t dest_size, const char *_src )
{
	const frog_uchar8_t *src = (const frog_uchar8_t *)_src;
	const frog_uchar8_t *src_end = src + strlen( _src );
	frog_uchar8_t *dst = (frog_uchar8_t *)_dst;
	frog_uchar8_t *dst_end = dst + dest_size;

	while ( src != src_end && dst != dst_end )
	{
		frog_uchar32_t glyph;
		const frog_uchar8_t *new_src = frog_decode_utf8( src, src_end, &glyph );

		if ( glyph <= 0x7F )
		{
			*dst = *src;
			++dst;
		}

		src = new_src;
	}
}

void CCreateMultiplayerGameGameplayPage::LoadGameOptionsList()
{
	mpcontrol_t *p, *n;

	for ( p = m_pList; p; p = n )
	{
		n = p->next;
		delete p->pControl;
		delete p->pPrompt;
		delete p;
	}
	m_pList = NULL;

	CScriptObject *pObj = m_pDescription->pObjList;

	mpcontrol_t *pCtrl;

	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;
	CScriptListItem *pListItem;

	Panel *objParent = m_pOptionsList;

	// The original call passes the larger hostname capacity to the persona buffer.
	char szHostName[256];
	char szPersonaName[128] = "";
	if ( SteamFriends() && SteamFriends()->GetPersonaName() )
	{
		SanitizeToAscii( szPersonaName, sizeof( szHostName ), SteamFriends()->GetPersonaName() );
		if ( !szPersonaName[0] )
		{
			strncpy( szPersonaName, "Someone", sizeof( szPersonaName ) );
		}
		size_t len = strlen( szPersonaName );
		for ( size_t i = len; i-- > 0; )
		{
			if ( szPersonaName[i] == ' ' )
				szPersonaName[i] = 0;
			else
				break;
		}
	}
	snprintf( szHostName, 255, "%s's Server", szPersonaName );
	szHostName[255] = 0;
	for ( ; pObj != NULL; pObj = pObj->pNext )
	{
		pCtrl = new mpcontrol_t( objParent, pObj->cvarname );
		pCtrl->type = pObj->type;
		switch ( pCtrl->type )
		{
		case O_BOOL:
			{
				pBox = new CheckButton( pCtrl, "DescCheckButton", pObj->prompt );
				pBox->SetSelected( pObj->fdefValue != 0.0f );
				pCtrl->pControl = pBox;
			}
			break;
		case O_NUMBER:
		case O_STRING:
			{
				pEdit = new TextEntry( pCtrl, "DescEdit" );

				if ( HLSDK_UNLIKELY( strcmp( pObj->cvarname, "hostname" ) == 0 ) )
					pEdit->InsertString( szHostName );
				else
					pEdit->InsertString( pObj->defValue );
				pCtrl->pControl = pEdit;
			}
			break;
		case O_LIST:
			{
				pCombo = new ComboBox( pCtrl, "DescEdit", 5, false );
				for ( pListItem = pObj->pListItems; pListItem; pListItem = pListItem->pNext ) pCombo->AddItem( pListItem->szItemText, NULL );
				pCombo->ActivateItemByRow( (int)pObj->fdefValue );
				pCtrl->pControl = pCombo;
			}
			break;
		}
		if ( pCtrl->type != O_BOOL )
		{
			pCtrl->pPrompt = new Label( pCtrl, "DescLabel", "" );
			pCtrl->pPrompt->SetContentAlignment( Label::a_west );
			pCtrl->pPrompt->SetTextInset( GetProportionalScaledValue( 5 ), 0 );
			pCtrl->pPrompt->SetText( pObj->prompt );
		}
		pCtrl->pScrObj = pObj;
		pCtrl->SetSize( GetProportionalScaledValue( 100 ), GetProportionalScaledValue( 28 ) );
		m_pOptionsList->AddItem( pCtrl );
		if ( m_pList )
		{
			mpcontrol_t *p = m_pList;
			while ( p->next ) p = p->next;
			p->next = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
	}
}

void CCreateMultiplayerGameGameplayPage::GatherCurrentValues()
{
	if ( !m_pDescription )
		return;

	// Read the current values from the controls.
	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;

	mpcontrol_t *pList;

	CScriptObject *pObj;
	CScriptListItem *pItem;

	char szValue[256];
	char strValue[256];
	wchar_t w_szStrValue[256];

	pList = m_pList;
	while ( pList )
	{
		pObj = pList->pScrObj;

		if ( HLSDK_UNLIKELY( !pList->pControl ) )
		{
			pObj->SetCurValue( pObj->defValue );
			pList = pList->next;
			continue;
		}

		switch ( pObj->type )
		{
		case O_BOOL:
			pBox = (CheckButton *)pList->pControl;
			sprintf( szValue, "%s", pBox->IsSelected() ? "1" : "0" );
			break;

		case O_NUMBER:
		case O_STRING:

			// Both string and numeric controls supply text.
			pEdit = (TextEntry *)pList->pControl;

			pEdit->GetText( strValue, sizeof( strValue ) );
			sprintf( szValue, "%s", strValue );
			break;
		case O_LIST:
			pCombo = (ComboBox *)pList->pControl;
			pCombo->GetText( w_szStrValue, 256 );
			{
				pItem = pObj->pListItems;
				int n = (int)pObj->fdefValue;
				(void)n;
				while ( pItem )
				{
					wchar_t *wLocalizedString = NULL;
					wchar_t w_szStrTemp[256];

					// The menu may contain a localized name.
					if ( pItem->szItemText[0] == '#' )
					{
						wLocalizedString = localize()->Find( pItem->szItemText );
					}

					if ( wLocalizedString )
					{
						wcsncpy( w_szStrTemp, wLocalizedString, 256 );
					}
					else
					{
						// No translation is available.
						// Compare the literal name.
						localize()->ConvertANSIToUnicode( pItem->szItemText, w_szStrTemp, sizeof( w_szStrTemp ) );
					}

					if ( !wcscmp( w_szStrTemp, w_szStrValue ) )
					{
						break;
					}

					// Only exact display text matches a list value.
					pItem = pItem->pNext;
				}

				if ( pItem )
				{
					sprintf( szValue, "%s", pItem->szValue );
				}
				else
				{
					sprintf( szValue, "%s", pObj->defValue );
				}
			}
			break;
		}

		UTIL_StripInvalidCharacters( szValue );

		strcpy( strValue, szValue );

		pObj->SetCurValue( strValue );

		pList = pList->next;
	}
}

CServerDescription::CServerDescription( CPanelListPanel *panel ) : CDescription( panel )
{
	setHint(
		"// NOTE:  THIS FILE IS AUTOMATICALLY REGENERATED, \r\n"
		"//DO NOT EDIT THIS HEADER, YOUR COMMENTS WILL BE LOST IF YOU DO\r\n"
		"// Multiplayer options script\r\n"
		"//\r\n"
		"// Format:\r\n"
		"//  Version [float]\r\n"
		"//  Options description followed by \r\n"
		"//  Options defaults\r\n"
		"//\r\n"
		"// Option description syntax:\r\n"
		"//\r\n"
		"//  \"cvar\" { \"Prompt\" { type [ type info ] } { default } }\r\n"
		"//\r\n"
		"//  type = \r\n"
		"//   BOOL   (a yes/no toggle)\r\n"
		"//   STRING\r\n"
		"//   NUMBER\r\n"
		"//   LIST\r\n"
		"//\r\n"
		"// type info:\r\n"
		"// BOOL                 no type info\r\n"
		"// NUMBER       min max range, use -1 -1 for no limits\r\n"
		"// STRING       no type info\r\n"
		"// LIST          delimited list of options value pairs\r\n"
		"//\r\n"
		"//\r\n"
		"// default depends on type\r\n"
		"// BOOL is \"0\" or \"1\"\r\n"
		"// NUMBER is \"value\"\r\n"
		"// STRING is \"value\"\r\n"
		"// LIST is \"index\", where index \"0\" is the first element of the list\r\n"
		"\r\n"
		"\r\n" );
	setDescription( "SERVER_OPTIONS" );
}

void CServerDescription::WriteScriptHeader( FileHandle_t fp )
{
	char am_pm[3] = "AM";
	struct tm newtime;
	time_t ltime;
	time( &ltime );
	struct tm *pTime = localtime( &ltime );
	memcpy( &newtime, pTime, sizeof( newtime ) );
	if ( newtime.tm_hour > 12 )
	{
		strcpy( am_pm, "PM" );
		newtime.tm_hour -= 12;
	}
	else if ( newtime.tm_hour == 0 ) newtime.tm_hour = 12;
	filesystem()->FPrintf( fp, (char *)getHint() );
	filesystem()->FPrintf( fp, "// Half-Life Server Configuration Layout Script (stores last settings chosen, too)\r\n" );
	filesystem()->FPrintf( fp, "// File generated:  %.19s %s\r\n", asctime( &newtime ), am_pm );
	filesystem()->FPrintf( fp, "//\r\n//\r\n// Cvar\t-\tSetting\r\n\r\n" );
	filesystem()->FPrintf( fp, "VERSION %.1f\r\n\r\n", 1.0 );
	filesystem()->FPrintf( fp, "DESCRIPTION SERVER_OPTIONS\r\n{\r\n" );
}

void CServerDescription::WriteFileHeader( FileHandle_t fp )
{
	char am_pm[3] = "AM";
	struct tm newtime;
	time_t ltime;
	time( &ltime );
	struct tm *pTime = localtime( &ltime );
	memcpy( &newtime, pTime, sizeof( newtime ) );
	if ( newtime.tm_hour > 12 )
	{
		strcpy( am_pm, "PM" );
		newtime.tm_hour -= 12;
	}
	else if ( newtime.tm_hour == 0 ) newtime.tm_hour = 12;
	filesystem()->FPrintf( fp, "// Half-Life Server Configuration Settings\r\n" );
	filesystem()->FPrintf( fp, "// DO NOT EDIT, GENERATED BY HALF-LIFE\r\n" );
	filesystem()->FPrintf( fp, "// File generated:  %.19s %s\r\n", asctime( &newtime ), am_pm );
	filesystem()->FPrintf( fp, "//\r\n//\r\n// Cvar\t-\tSetting\r\n\r\n" );
}
