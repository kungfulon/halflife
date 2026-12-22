#include <ScriptObject.h>
#include <MultiplayerAdvancedDialog.h>
#include "PanelListPanel.h"
#include "ModInfo.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/Controls.h"
#include "FileSystem.h"
#include "common.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>

using namespace vgui2;

CMultiplayerAdvancedPage::CMultiplayerAdvancedPage( Panel *parent )
	: PropertyPage( parent, "MultiplayerAdvancedDialog", true )
{
	m_pListPanel = new CPanelListPanel( this, "PanelListPanel", false );
	m_pList = NULL;
	m_pDescription = new CInfoDescription( m_pListPanel );
	m_pDescription->InitFromFile( "user.scr" );
	m_pDescription->TransferCurrentValues( NULL );
	CreateControls();
	LoadControlSettings( "Resource\\MultiplayerAdvancedPage.res", NULL );
}

CMultiplayerAdvancedDialog::CMultiplayerAdvancedDialog( Panel *parent )
	: CTaskFrame( parent, "MultiplayerAdvancedDialog", true, false )
{
	SetBounds( 0, 0, GetProportionalScaledValue( 372 ), GetProportionalScaledValue( 160 ) );
	SetSizeable( false );
	MakePopup( true, false );
	SetCloseSound( "sound/UI/launch_dnmenu1.wav" );
	g_pTaskbar->AddTask( GetVPanel() );
	SetTitle( "#GameUI_MultiplayerAdvanced", true );
	Button *cancel = new Button( this, "Cancel", "#GameUI_Cancel" );
	cancel->SetCommand( "Close" );
	Button *ok = new Button( this, "OK", "#GameUI_OK" );
	ok->SetCommand( "Ok" );
	m_pListPanel = new CPanelListPanel( this, "PanelListPanel", false );
	m_pList = NULL;
	m_pDescription = new CInfoDescription( m_pListPanel );
	m_pDescription->InitFromFile( "user.scr" );
	m_pDescription->TransferCurrentValues( NULL );
	CreateControls();
	LoadControlSettings( "Resource\\MultiplayerAdvancedDialog.res", NULL );
}

CMultiplayerAdvancedDialog::~CMultiplayerAdvancedDialog()
{
}

CMultiplayerAdvancedPage::~CMultiplayerAdvancedPage()
{
}

void CMultiplayerAdvancedDialog::OnClose()
{
	Frame::OnClose();
	MarkForDeletion();
}

void CMultiplayerAdvancedDialog::OnCommand( const char *command )
{
	if ( !strcasecmp( command, "Ok" ) )
	{
		SaveValues();
		OnClose();
	}
	else
		Frame::OnCommand( command );
}

void CMultiplayerAdvancedPage::OnResetData()
{
	GatherCurrentValues();
}

void CMultiplayerAdvancedPage::OnApplyChanges()
{
	SaveValues();
}

void CMultiplayerAdvanced::GatherCurrentValues()
{
	if ( !m_pDescription ) return;
	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;
	mpcontrol_t *pList;
	CScriptObject *pObj;
	CScriptListItem *pItem;
	char szValue[256];
	char strValue[256];
	pList = m_pList;
	while ( pList )
	{
		pObj = pList->pScrObj;
		if ( !pList->pControl )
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
			pEdit = (TextEntry *)pList->pControl;
			pEdit->GetText( strValue, sizeof( strValue ) );
			sprintf( szValue, "%s", strValue );
			break;
		case O_LIST:
		{
			pCombo = (ComboBox *)pList->pControl;
			int activeItem = pCombo->GetActiveItem();
			pItem = pObj->pListItems;
			int n = (int)pObj->fdefValue;
			while ( pItem )
			{
				if ( activeItem-- == 0 ) break;
				pItem = pItem->pNext;
			}
			if ( pItem )
			{
				sprintf( szValue, "%s", pItem->szValue );
				break;
			}
			sprintf( szValue, "%s", pObj->defValue );
			break;
		}
		default:
			break;
		}
		UTIL_StripInvalidCharacters( szValue );
		strcpy( strValue, szValue );
		pObj->SetCurValue( strValue );
		pList = pList->next;
	}
}

void CMultiplayerAdvanced::CreateControls()
{
	DestroyControls();
	CScriptObject *pObj;
	mpcontrol_t *pCtrl;
	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;
	CScriptListItem *pListItem;
	pObj = m_pDescription->pObjList;
	Panel *objParent = m_pListPanel;
	for ( ; pObj; pObj = pObj->pNext )
	{
		pCtrl = new mpcontrol_t( objParent, "mpcontrol_t" );
		pCtrl->type = pObj->type;
		switch ( pCtrl->type )
		{
		case O_BOOL:
		{
			pBox = new CheckButton( pCtrl, "DescCheckButton", pObj->prompt );
			pBox->SetSelected( pObj->fdefValue != 0.0f );
			pCtrl->pControl = pBox;
			break;
		}
		case O_NUMBER:
		case O_STRING:
		{
			pEdit = new TextEntry( pCtrl, "DescTextEntry" );
			pEdit->InsertString( pObj->defValue );
			pCtrl->pControl = pEdit;
			break;
		}
		case O_LIST:
		{
			pCombo = new ComboBox( pCtrl, "DescComboBox", 5, false );
			for ( pListItem = pObj->pListItems; pListItem; pListItem = pListItem->pNext )
				pCombo->AddItem( pListItem->szItemText, NULL );
			pCombo->ActivateItemByRow( (int)pObj->fdefValue );
			pCtrl->pControl = pCombo;
			break;
		}
		default:
			break;
		}
		if ( pCtrl->type != O_BOOL )
		{
			pCtrl->pPrompt = new Label( pCtrl, "DescLabel", "" );
			pCtrl->pPrompt->SetContentAlignment( Label::a_west );
			pCtrl->pPrompt->SetTextInset( GetPanel()->GetProportionalScaledValue( 5 ), 0 );
			pCtrl->pPrompt->SetText( pObj->prompt );
		}
		pCtrl->pScrObj = pObj;
		pCtrl->SetSize( GetPanel()->GetProportionalScaledValue( 100 ), GetPanel()->GetProportionalScaledValue( 28 ) );
		m_pListPanel->AddItem( pCtrl );
		if ( !m_pList )
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			mpcontrol_t *p = m_pList;
			while ( p->next )
				p = p->next;
			p->next = pCtrl;
			pCtrl->next = NULL;
		}
	}
}

void CMultiplayerAdvanced::DestroyControls()
{
	mpcontrol_t *p = m_pList;
	mpcontrol_t *n;
	while ( p )
	{
		n = p->next;
		delete p->pControl;
		delete p->pPrompt;
		delete p;
		p = n;
	}
	m_pList = NULL;
}

void CMultiplayerAdvanced::SaveValues()
{
	GatherCurrentValues();
	if ( m_pDescription )
	{
		m_pDescription->WriteToConfig();
		FileHandle_t fp = filesystem()->Open( "user.scr", "wb", "GAMECONFIG" );
		if ( fp )
		{
			m_pDescription->WriteToScriptFile( fp );
			filesystem()->Close( fp );
		}
	}
}

void CInfoDescription::WriteScriptHeader( FileHandle_t fp )
{
	char am_pm[3] = "AM";
	struct tm newtime;
	time_t ltime;
	time( &ltime );
	struct tm *pTime = localtime( &ltime );
	memcpy( &newtime, pTime, sizeof( newtime ) );
	filesystem()->FPrintf( fp, (char *)getHint() );
	filesystem()->FPrintf( fp, "// Half-Life User Info Configuration Layout Script (stores last settings chosen, too)\r\n" );
	filesystem()->FPrintf( fp, "// File generated:  %.19s %s\r\n", asctime( &newtime ), am_pm );
	filesystem()->FPrintf( fp, "//\r\n//\r\n// Cvar\t-\tSetting\r\n\r\n" );
	filesystem()->FPrintf( fp, "VERSION %.1f\r\n\r\n", 1.0 );
	filesystem()->FPrintf( fp, "DESCRIPTION INFO_OPTIONS\r\n{\r\n" );
}

void CInfoDescription::WriteFileHeader( FileHandle_t fp )
{
	char am_pm[3] = "AM";
	time_t ltime;
	struct tm newtime;
	time( &ltime );
	newtime = *localtime( &ltime );
	filesystem()->FPrintf( fp, "// Half-Life User Info Configuration Settings\r\n" );
	filesystem()->FPrintf( fp, "// DO NOT EDIT, GENERATED BY HALF-LIFE\r\n" );
	filesystem()->FPrintf( fp, "// File generated:  %.19s %s\r\n", asctime( &newtime ), am_pm );
	filesystem()->FPrintf( fp, "//\r\n//\r\n// Cvar\t-\tSetting\r\n\r\n" );
}

CInfoDescription::CInfoDescription( CPanelListPanel *panel ) : CDescription( panel )
{
	setHint(
		"// NOTE:  THIS FILE IS AUTOMATICALLY REGENERATED, \r\n"
		"//DO NOT EDIT THIS HEADER, YOUR COMMENTS WILL BE LOST IF YOU DO\r\n"
		"// User options script\r\n"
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
	setDescription( "INFO_OPTIONS" );
}

bool CInfoDescription::InitFromFile( char *pszFileName )
{
	bool ret = CDescription::InitFromFile( pszFileName );
	if ( !strcasecmp( ModInfo().GetGameDescription(), "Condition Zero" ) )
	{
		for ( CScriptObject *p = pObjList; p; p = p->pNext )
		{
			if ( !strcasecmp( p->cvarname, "cl_tutor" ) )
				strcpy( p->cvarname, "tutor_enable" );
		}
	}
	CDescription *tmp = new CInfoDescription( NULL );
	FileHandle_t file = filesystem()->Open( "user_default.scr", "rb", NULL );
	if ( file )
	{
		int len = filesystem()->Size( file );
		byte *buffer = new byte[len];
		filesystem()->Read( buffer, len, file );
		filesystem()->Close( file );
		char *pBuffer = (char *)buffer;
		tmp->ReadFromBuffer( &pBuffer );
		delete[] buffer;
	}
	CScriptObject *defaultItem = tmp->pObjList;
	CScriptObject *userItem;
	while ( defaultItem )
	{
		bool found = false;
		userItem = pObjList;
		while ( userItem )
		{
			if ( !strcasecmp( userItem->cvarname, defaultItem->cvarname ) )
			{
				found = true;
				break;
			}
			userItem = userItem->pNext;
		}
		if ( !found )
		{
			CScriptObject *pObj = new CScriptObject;
			*pObj = *defaultItem;
			pObj->pListItems = NULL;
			CScriptListItem *pDefaultItem = defaultItem->pListItems;
			while ( pDefaultItem )
			{
				CScriptListItem *pItem = new CScriptListItem;
				*pItem = *pDefaultItem;
				pObj->AddItem( pItem );
				pDefaultItem = pDefaultItem->pNext;
			}
			AddObject( pObj );
		}
		defaultItem = defaultItem->pNext;
	}
	delete tmp;
	return ret;
}
