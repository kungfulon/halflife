#include "LabeledCommandComboBox.h"
#include "vgui_controls/Controls.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include "EngineInterface.h"
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

CLabeledCommandComboBox::CLabeledCommandComboBox( Panel *parent, const char *panelName )
	: ComboBox( parent, panelName, 6, false )
{
	AddActionSignalTarget( this );
	m_iCurrentSelection = -1;
	m_iStartSelection = -1;
}

CLabeledCommandComboBox::~CLabeledCommandComboBox() {}

void CLabeledCommandComboBox::DeleteAllItems()
{
	ComboBox::DeleteAllItems();
	m_Items.RemoveAll();
}

bool CLabeledCommandComboBox::HasItem( const char *text ) const
{
	for ( int i = 0; i < m_Items.Count(); ++i )
		if ( !strcmp( text, m_Items[i].name ) ) return true;
	return false;
}

void CLabeledCommandComboBox::AddItem( const char *text, const char *engineCommand )
{
	int idx = m_Items.AddToTail();
	COMMANDITEM *item = &m_Items[idx];
	item->comboBoxID = ComboBox::AddItem( text, NULL );
	strcpy( item->name, text );
	if ( text[0] == '#' )
	{
		wchar_t *localized = localize()->Find( text );
		if ( localized ) localize()->ConvertUnicodeToANSI( localized, item->name, sizeof( item->name ) );
	}
	strcpy( item->command, engineCommand );
}

void CLabeledCommandComboBox::ActivateItem( int index )
{
	if ( index < m_Items.Count() )
	{
		ComboBox::ActivateItem( m_Items[index].comboBoxID );
		m_iCurrentSelection = index;
	}
}

const char *CLabeledCommandComboBox::GetActiveItemCommand()
{
	return m_iCurrentSelection == -1 ? NULL : m_Items[m_iCurrentSelection].command;
}

void CLabeledCommandComboBox::SetInitialItem( int index )
{
	if ( index < m_Items.Count() )
	{
		m_iStartSelection = index;
		int comboBoxID = m_Items[index].comboBoxID;
		ActivateItem( comboBoxID );
	}
}

void CLabeledCommandComboBox::ApplyChanges()
{
	if ( m_iCurrentSelection != -1 && m_Items.Count() > 0 )
	{
		engine->pfnClientCmd( m_Items[m_iCurrentSelection].command );
		m_iStartSelection = m_iCurrentSelection;
	}
}

void CLabeledCommandComboBox::Reset()
{
	if ( m_iStartSelection != -1 ) ActivateItem( m_iStartSelection );
}

bool CLabeledCommandComboBox::HasBeenModified()
{
	return m_iStartSelection != m_iCurrentSelection;
}

void CLabeledCommandComboBox::OnTextChanged( const char *text )
{
	for ( int i = 0; i < m_Items.Count(); ++i )
	{
		if ( !stricmp( m_Items[i].name, text ) )
		{
			m_iCurrentSelection = i;
			break;
		}
	}
	if ( m_iStartSelection != m_iCurrentSelection ) PostActionSignal( new KeyValues( "ControlModified" ) );
}
