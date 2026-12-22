#include <algorithm>
#include <math.h>
#include <string.h>
#include "hud.h"
#include "cl_util.h"
#include "buy_preset_weapon_info.h"
#include "WeaponSetLabel.h"
#include "shared_util.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/TextImage.h"
#include "vgui/IImage.h"
#include "vgui/ILocalize.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"

using namespace vgui2;

WeaponImageInfo::WeaponImageInfo()
{
	m_needLayout = m_isCentered = false;
	m_left = m_top = m_wide = m_tall = 0;
	m_isPrimary = false;
	memset( &m_weapon, 0, sizeof( m_weapon ) );
	memset( &m_ammo, 0, sizeof( m_ammo ) );
	m_weaponScale = m_ammoScale = 0;
	m_pAmmoText = new TextImage( "" );
}

WeaponImageInfo::~WeaponImageInfo()
{
	delete m_pAmmoText;
}

void WeaponImageInfo::ApplyTextSettings( IScheme *pScheme, bool isProportional )
{
	Color color = pScheme->GetColor( "BaseText", Color() );
	m_pAmmoText->SetColor( color );
	m_pAmmoText->SetFont( pScheme->GetFont( "Default", isProportional ) );
	m_pAmmoText->SetWrap( false );
}

void WeaponImageInfo::SetBounds( int left, int top, int wide, int tall )
{
	m_left = left;
	m_top = top;
	m_wide = wide;
	m_tall = tall;
	m_needLayout = true;
}

void WeaponImageInfo::SetCentered( bool isCentered )
{
	m_isCentered = isCentered;
	m_needLayout = true;
}

void WeaponImageInfo::SetScaleAt1024( int weaponScale, int ammoScale )
{
	m_weaponScale = weaponScale;
	m_ammoScale = ammoScale;
	m_needLayout = true;
}

void WeaponImageInfo::SetWeapon( const BuyPresetWeapon *pWeapon, bool isPrimary, bool useCurrentAmmoType )
{
	m_pAmmoText->SetText( L"" );
	m_weapon.image = NULL;
	m_ammo.image = NULL;
	m_isPrimary = isPrimary;

	if ( !pWeapon )
		return;

	wchar_t *multiplierString = localize()->Find( "#Cstrike_BuyMenuPresetMultiplier" );
	if ( !multiplierString )
		multiplierString = L"";
	const int BufLen = 32;
	wchar_t buf[BufLen];

	if ( pWeapon->GetAmmoType() == AMMO_CLIPS )
	{
		WeaponIdType weaponID = pWeapon->GetWeaponID();
		const WeaponInfoStruct *info = GetWeaponInfo( weaponID );
		int numClips = pWeapon->GetAmmoAmount();
		if ( info )
		{
			int maxClips = info->buyClipSize > 0 ? (int)ceilf( (float)info->maxRounds / info->buyClipSize ) : 0;
			numClips = std::min( maxClips, numClips );
			m_weapon.image = scheme()->GetImage( ImageFnameFromWeaponID( weaponID, m_isPrimary ), true );
			if ( !numClips )
			{
				m_ammo.image = NULL;
			}
			else
			{
				if ( info->ammoType == AMMO_BUCKSHOT )
					m_ammo.image = scheme()->GetImage( "gfx/vgui/shell", true );
				else if ( isPrimary )
					m_ammo.image = scheme()->GetImage( "gfx/vgui/bullet", true );
				else
					m_ammo.image = scheme()->GetImage( "gfx/vgui/cartridge", true );
			}

			if ( numClips > 1 )
			{
				localize()->ConstructString( buf, sizeof( buf ), multiplierString, 1, NumAsWString( numClips ) );
				m_pAmmoText->SetText( buf );
			}
			else
			{
				m_pAmmoText->SetText( L"" );
			}
		}
		else if ( numClips > 0 || !useCurrentAmmoType )
		{
			if ( useCurrentAmmoType )
			{
				WeaponIdType currentID = ClientWeaponIDToGameWeaponID( GetClientWeaponID( isPrimary ) );
				m_weapon.image = scheme()->GetImage( ImageFnameFromWeaponID( currentID, m_isPrimary ), true );
				info = GetWeaponInfo( currentID );
				if ( !info )
				{
					numClips = 0;
					m_weapon.image = NULL;
				}
				else if ( info->ammoType == AMMO_BUCKSHOT )
					m_ammo.image = scheme()->GetImage( "gfx/vgui/shell", true );
				else if ( isPrimary )
					m_ammo.image = scheme()->GetImage( "gfx/vgui/bullet", true );
				else
					m_ammo.image = scheme()->GetImage( "gfx/vgui/cartridge", true );
			}
			else
			{
				m_weapon.image = scheme()->GetImage( ImageFnameFromWeaponID( weaponID, m_isPrimary ), true );
				if ( !numClips )
					m_ammo.image = NULL;
				else if ( isPrimary )
					m_ammo.image = scheme()->GetImage( "gfx/vgui/bullet", true );
				else
					m_ammo.image = scheme()->GetImage( "gfx/vgui/cartridge", true );
			}

			if ( numClips > 1 )
			{
				localize()->ConstructString( buf, sizeof( buf ), multiplierString, 1, NumAsWString( numClips ) );
				m_pAmmoText->SetText( buf );
			}
			else
			{
				m_pAmmoText->SetText( L"" );
			}
		}
	}
	m_needLayout = true;
}

void WeaponImageInfo::Paint()
{
	if ( m_needLayout )
		PerformLayout();
	m_weapon.Paint();
	m_ammo.Paint();
}

void WeaponImageInfo::PaintText()
{
	if ( m_needLayout )
		PerformLayout();
	m_pAmmoText->Paint();
}

void WeaponImageInfo::PerformLayout()
{
	m_needLayout = false;
	m_weapon.FitInBounds( m_left, m_top, (int)( m_wide * 0.8 ), m_tall, m_isCentered, m_weaponScale, false );

	int ammoX = std::min( m_weapon.w, 5 * m_wide / 6 );
	int ammoSize = 9 * m_tall / 16;
	if ( !m_isPrimary )
	{
		ammoSize = 25 * ammoSize / 40;
		ammoX = std::min( m_weapon.w * 3 / 4, 5 * m_wide / 6 );
	}
	if ( ammoX + ammoSize > m_wide )
		ammoX = m_wide - ammoSize;

	m_ammo.FitInBounds( m_left + ammoX, m_top + m_tall - ammoSize, ammoSize, ammoSize, false, m_ammoScale, true );

	int w, h;
	m_pAmmoText->ResizeImageToContent();
	m_pAmmoText->GetSize( w, h );
	if ( m_isPrimary )
	{
		if ( m_ammoScale < 75 )
			m_pAmmoText->SetPos( m_left + ammoX + ammoSize * 1.25f - w, m_top + m_tall - h );
		else
			m_pAmmoText->SetPos( m_left + ammoX + ammoSize - w, m_top + m_tall - h );
	}
	else
	{
		m_pAmmoText->SetPos( m_left + ammoX + ammoSize, m_top + m_tall - h );
	}
}

WeaponLabel::WeaponLabel( Panel *parent, const char *panelName ) : Panel( parent, panelName )
{
	SetSize( 10, 10 );
	SetMouseInputEnabled( false );
}

WeaponLabel::~WeaponLabel()
{
}

void WeaponLabel::SetWeapon( const BuyPresetWeapon *pWeapon, bool isPrimary, bool showAmmo )
{
	BuyPresetWeapon weapon( WEAPON_NONE );
	if ( pWeapon )
		weapon = *pWeapon;
	if ( !showAmmo )
		weapon.SetAmmoAmount( 0 );
	m_weapon.SetWeapon( &weapon, isPrimary, false );
}

void WeaponLabel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	m_weapon.ApplyTextSettings( pScheme, IsProportional() );
}

void WeaponLabel::PerformLayout()
{
	Panel::PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	m_weapon.SetBounds( 0, 0, wide, tall );
}

void WeaponLabel::Paint()
{
	Panel::Paint();
	m_weapon.Paint();
	m_weapon.PaintText();
}

ItemImageInfo::ItemImageInfo()
{
	m_needLayout = false;
	m_left = m_top = m_wide = m_tall = 0;
	m_count = 0;
	memset( &m_image, 0, sizeof( m_image ) );
	m_pText = new TextImage( "" );
	SetBounds( 0, 0, 100, 100 );
}

ItemImageInfo::~ItemImageInfo()
{
	delete m_pText;
}

void ItemImageInfo::ApplyTextSettings( IScheme *pScheme, bool isProportional )
{
	Color color = pScheme->GetColor( "BaseText", Color() );
	m_pText->SetColor( color );
	m_pText->SetFont( pScheme->GetFont( "Default", isProportional ) );
	m_pText->SetWrap( false );
}

void ItemImageInfo::SetBounds( int left, int top, int wide, int tall )
{
	m_left = left;
	m_top = top;
	m_wide = wide;
	m_tall = tall;
	m_needLayout = true;
}

void ItemImageInfo::SetItem( const char *imageFname, int count )
{
	m_pText->SetText( L"" );
	m_count = count;
	if ( imageFname )
		m_image.image = scheme()->GetImage( imageFname, true );

	if ( count > 1 )
	{
		wchar_t *multiplierString = localize()->Find( "#Cstrike_BuyMenuPresetMultiplier" );
		if ( !multiplierString )
			multiplierString = L"";
		const int BufLen = 32;
		wchar_t buf[BufLen];
		localize()->ConstructString( buf, sizeof( buf ), multiplierString, 1, NumAsWString( count ) );
		m_pText->SetText( buf );
	}
	m_needLayout = true;
}

void ItemImageInfo::Paint()
{
	if ( m_needLayout )
		PerformLayout();
	if ( m_count )
		m_image.Paint();
}

void ItemImageInfo::PaintText()
{
	if ( m_needLayout )
		PerformLayout();
	m_pText->Paint();
}

void ItemImageInfo::PerformLayout()
{
	m_needLayout = false;
	m_image.FitInBounds( m_left, m_top, m_wide, m_tall, false, 0, false );

	int w, h;
	m_pText->ResizeImageToContent();
	m_pText->GetSize( w, h );
	m_pText->SetPos( m_left + m_image.w - w, m_top + m_tall - h );
}

EquipmentLabel::EquipmentLabel( Panel *parent, const char *panelName, const char *imageFname ) : Panel( parent, panelName )
{
	SetSize( 10, 10 );
	m_item.SetItem( imageFname, 0 );
	SetMouseInputEnabled( false );
}

EquipmentLabel::~EquipmentLabel()
{
}

void EquipmentLabel::SetItem( const char *imageFname, int count )
{
	m_item.SetItem( imageFname, count );
}

void EquipmentLabel::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	m_item.ApplyTextSettings( pScheme, IsProportional() );
}

void EquipmentLabel::PerformLayout()
{
	Panel::PerformLayout();
	int wide, tall;
	GetSize( wide, tall );
	m_item.SetBounds( 0, 0, wide, tall );
}

void EquipmentLabel::Paint()
{
	Panel::Paint();
	m_item.Paint();
	m_item.PaintText();
}

void DrawDashedLine( int x0, int y0, int x1, int y1, int dashLen, int gapLen )
{
	if ( x1 - x0 > y1 - y0 )
	{
		do
		{
			if ( x0 + dashLen > x1 )
				surface()->DrawFilledRect( x0, y0, x1, y1 + 1 );
			else
				surface()->DrawFilledRect( x0, y0, x0 + dashLen, y1 + 1 );
			x0 += dashLen;
			x0 += gapLen;
		}
		while ( x0 <= x1 );
	}
	else
	{
		do
		{
			if ( y0 + dashLen > y1 )
				surface()->DrawFilledRect( x0, y0, x1 + 1, y1 );
			else
				surface()->DrawFilledRect( x0, y0, x1 + 1, y0 + dashLen );
			y0 += dashLen;
			y0 += gapLen;
		}
		while ( y0 <= y1 );
	}
}

void ImageInfo::Paint()
{
	if ( image )
	{
		image->SetSize( w, h );
		image->SetPos( x, y );
		image->Paint();
		image->SetSize( 0, 0 );
	}
}

void ImageInfo::FitInBounds( int baseX, int baseY, int width, int height, bool center, int scaleAt1024, bool halfHeight )
{
	if ( !image )
		return;

	image->GetContentSize( fullW, fullH );
	if ( scaleAt1024 )
	{
		int screenW, screenH;
		surface()->GetScreenSize( screenW, screenH );

		w = fullW * screenW / 1024 * scaleAt1024 / 100;
		h = fullH * screenW / 1024 * scaleAt1024 / 100;

		if ( fullH > 64 && scaleAt1024 == 100 )
		{
			w = w * 64 / fullH;
			h = h * 64 / fullH;
		}
		if ( h > height * 1.2 )
			scaleAt1024 = 0;
	}

	if ( !scaleAt1024 )
	{
		w = fullW;
		h = fullH;
		if ( h != height )
		{
			w = (int)( (float)w * height / h );
			h = height;
		}
		if ( w > width )
		{
			h = (int)( (float)h * width / w );
			w = width;
		}
	}

	if ( center )
		x = baseX + ( width - w ) / 2;
	else
		x = baseX;
	y = baseY + ( height - h ) / 2;
}
