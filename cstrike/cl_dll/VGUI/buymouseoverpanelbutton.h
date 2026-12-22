#ifndef BUYMOUSEOVERPANELBUTTON_H
#define BUYMOUSEOVERPANELBUTTON_H

#include "game_controls/mouseoverpanelbutton.h"
#include "vgui/KeyValues.h"
#include "buy_presets.h"
#include "hud.h"

class BuyMouseOverPanelButton : public MouseOverPanelButton
{
	int m_iPrice;
	int m_iASRestrict;
	int m_iDEUseOnly;

public:
	BuyMouseOverPanelButton( vgui2::Panel *parent, const char *name, vgui2::Panel *panel )
		: MouseOverPanelButton( parent, name, panel )
	{
		m_iPrice = 0;
		m_iASRestrict = 0;
		m_iDEUseOnly = 0;
	}

	virtual void ApplySettings( KeyValues *resourceData )
	{
		MouseOverPanelButton::ApplySettings( resourceData );
		KeyValues *kv = resourceData->FindKey( "cost" );
		if ( kv )
			m_iPrice = kv->GetInt();
		kv = resourceData->FindKey( "as_restrict" );
		if ( kv )
			m_iASRestrict = kv->GetInt();
		kv = resourceData->FindKey( "de_useonly" );
		if ( kv )
			m_iDEUseOnly = kv->GetInt();
		SetPriceState();
		SetMapTypeState();
	}

	int GetASRestrict() { return m_iASRestrict; }
	int GetDEUseOnly() { return m_iDEUseOnly; }

	virtual void PerformLayout()
	{
		MouseOverPanelButton::PerformLayout();
		SetPriceState();
		SetMapTypeState();
	}

	void SetPriceState()
	{
		if ( m_iPrice && m_iPrice > gHUD.m_accountBalance.GetBalance() )
			SetEnabled( false );
		else
			SetEnabled( true );
	}

	void SetMapTypeState()
	{
		if ( IsASMapType() && m_iASRestrict )
			SetEnabled( false );
		if ( !IsDEMapType() )
		{
			if ( m_iDEUseOnly )
				SetEnabled( false );
		}
	}
};

#endif // BUYMOUSEOVERPANELBUTTON_H
