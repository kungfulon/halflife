#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "shared_util.h"
#include "game_controls/iviewport.h"
#include "vgui/KeyValues.h"
#include "vgui_controls/Controls.h"
#include "buy_presets.h"
#include "buy_preset_debug.h"

BuyPresetManager *TheBuyPresets = NULL;
cvar_t *cl_preset_debug = NULL;

int __MsgFunc_ItemStatus( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	int items = READ_BYTE();
	TheBuyPresets->SetNightvision( (items & 1) != 0 );
	TheBuyPresets->SetDefuser( (items & 2) != 0 );
	return 0;
}

void __CmdFunc_BuyPresetEdit()
{
	if ( gViewPortInterface && gViewPortInterface->GetCurrentMenuID() != 38 &&
		 gViewPortInterface->GetCurrentMenuID() != 39 )
		ShowBuyPresetMainMenu( true, 1 );
}

void __CmdFunc_BuyPreset()
{
	if ( gEngfuncs.Cmd_Argc() != 2 )
	{
		if ( IsPresetDebuggingEnabled() )
			gEngfuncs.Con_DPrintf( "buy_preset: no preset specified\n" );
		if ( TheBuyPresets->GetNumPresets() )
			gEngfuncs.Con_Printf( "usage:  buy_preset <1...%d>\n", TheBuyPresets->GetNumPresets() );
		else
			gEngfuncs.Con_Printf( "buy_preset: no presets are defined\n" );
		PlaySound( "common/wpn_select.wav", 1.0f );
		return;
	}

	int presetIndex = atoi( gEngfuncs.Cmd_Argv( 1 ) ) - 1;
	if ( presetIndex < 0 || presetIndex >= TheBuyPresets->GetNumPresets() )
	{
		if ( IsPresetDebuggingEnabled() )
			gEngfuncs.Con_DPrintf( "buy_preset: preset %d doesn't exist\n", presetIndex );
		if ( TheBuyPresets->GetNumPresets() )
			gEngfuncs.Con_Printf( "usage:  buy_preset <1...%d>\n", TheBuyPresets->GetNumPresets() );
		else
			gEngfuncs.Con_Printf( "buy_preset: no presets are defined\n" );
		PlaySound( "common/wpn_select.wav", 1.0f );
		return;
	}
	TheBuyPresets->PurchasePreset( presetIndex, false );
}

BuyPresetManager::BuyPresetManager()
{
	m_hasNightvision = false;
	m_hasDefuser = false;
	m_rebuyString = NULL;
	Reset();

	HOOK_MESSAGE( ItemStatus );
	if ( gHUD.IsGame( "czero" ) )
	{
		HOOK_COMMAND( "buy_preset", BuyPreset );
		HOOK_COMMAND( "buy_preset_edit", BuyPresetEdit );
	}
}

void BuyPresetManager::Reset()
{
	m_presets.clear();
	if ( m_rebuyString )
	{
		delete[] m_rebuyString;
		m_rebuyString = NULL;
	}

	KeyValues *data;
	KeyValues *presetKey;
	m_presets.clear();
	data = new KeyValues( "Presets" );
	data->LoadFromFile( vgui2::filesystem(), "BuyPresets.vdf" );
	presetKey = data->GetFirstSubKey();
	while ( presetKey )
	{
		BuyPreset preset;
		preset.Parse( presetKey );
		m_presets.push_back( preset );
		presetKey = presetKey->GetNextKey();
	}

	if ( !m_presets.size() )
	{
		ResetEditToDefaults();
		SetPresets( GetEditPresets() );
	}
	while ( m_presets.size() < 4 )
	{
		BuyPreset preset;
		m_presets.push_back( preset );
	}
	data->deleteThis();
	ResetEditPresets();
}

void BuyPresetManager::ResetEditToDefaults()
{
	m_editPresets.clear();
	KeyValues *data = new KeyValues( "Presets" );
	data->LoadFromFile( vgui2::filesystem(), "BuyPresetsDefault.vdf" );
	KeyValues *presetKey = data->GetFirstSubKey();
	while ( presetKey )
	{
		BuyPreset preset;
		preset.Parse( presetKey );
		m_editPresets.push_back( preset );
		presetKey = presetKey->GetNextKey();
	}
	data->deleteThis();
}

void BuyPresetManager::Save()
{
	// The original constructs the root twice and only releases the second.
	KeyValues *data = new KeyValues( "Presets" );
	data = new KeyValues( "Presets" );
	for ( BuyPresetListIt it = m_presets.begin(); it != m_presets.end(); ++it )
		it->Save( data );
	data->SaveToFile( vgui2::filesystem(), "BuyPresets.vdf" );
	data->deleteThis();
}

const BuyPreset *BuyPresetManager::GetPreset( int index ) const
{
	if ( index < 0 || index >= m_presets.size() )
		return NULL;
	return &m_presets[index];
}

BuyPreset *BuyPresetManager::GetEditPreset( int index )
{
	if ( index < 0 || index >= m_editPresets.size() )
		return NULL;
	return &m_editPresets[index];
}

void BuyPresetManager::PurchasePreset( int presetIndex, bool withCareer )
{
	if ( presetIndex >= 0 && GetNumPresets() > (unsigned int)presetIndex )
	{
		const BuyPreset *preset = &m_presets[presetIndex];
		int setIndex;
		for ( setIndex = 0; setIndex < preset->GetNumSets(); ++setIndex )
		{
			const WeaponSet *itemSet = preset->GetSet( setIndex );
			if ( itemSet )
			{
				int currentCost;
				WeaponSet currentSet;
				itemSet->GetCurrent( currentCost, currentSet, withCareer );
				if ( currentCost > 0 )
				{
					if ( IsPresetDebuggingEnabled() )
						gEngfuncs.Con_DPrintf( "buy_preset: buying %ls for a total of $%d.\n", preset->GetName(), currentCost );
					char buf[BUY_PRESET_COMMAND_LEN];
					currentSet.GenerateBuyCommands( buf );
					if ( IsPresetDebuggingEnabled() )
						gEngfuncs.Con_DPrintf( "%s\n", buf );
					gEngfuncs.pfnClientCmd( buf );
					return;
				}
				if ( currentCost == 0 )
				{
					if ( setIndex == 0 )
					{
						if ( IsPresetDebuggingEnabled() )
							gEngfuncs.Con_DPrintf( "buy_preset: already have a complete %ls set.\n", preset->GetName() );
						PlaySound( "common/wpn_moveselect.wav", 1.0f );
						return;
					}
					break;
				}
			}
		}
		if ( IsPresetDebuggingEnabled() )
			gEngfuncs.Con_DPrintf( "buy_preset: can't afford anything better from %ls.\n", preset->GetName() );
		PlaySound( "common/wpn_moveselect.wav", 1.0f );
	}
	else
	{
		if ( IsPresetDebuggingEnabled() )
			gEngfuncs.Con_DPrintf( "buy_preset: preset %d doesn't exist.\n", presetIndex );
		PlaySound( "common/wpn_select.wav", 1.0f );
	}
}

const char *BuyPresetManager::GetRebuyString()
{
	if ( m_rebuyString )
		return m_rebuyString;
	else
	{
		const int BufLen = 1024;
		char *fileBuffer = (char *)gEngfuncs.COM_LoadFile( "rebuy.txt", 5, NULL );
		char token[BufLen];
		if ( !fileBuffer )
			return "";

		char *remainder = fileBuffer;
		char rebuystring[BufLen] = "";
		bool first = true;
		remainder = gEngfuncs.COM_ParseFile( remainder, token );
		while ( remainder )
		{
			if ( !first )
				strncat( rebuystring, " ", BufLen );
			first = false;
			strncat( rebuystring, token, BufLen );
			remainder = gEngfuncs.COM_ParseFile( remainder, token );
		}
		gEngfuncs.COM_FreeFile( fileBuffer );
		m_rebuyString = CloneString( rebuystring );
	}
	return m_rebuyString;
}

int BuyPresetManager::GetAutobuyPresetIndex() const
{
	return -1;
}
