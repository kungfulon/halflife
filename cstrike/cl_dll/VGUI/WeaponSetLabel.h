#ifndef WEAPONSETLABEL_H
#define WEAPONSETLABEL_H

#include "vgui_controls/EditablePanel.h"

namespace vgui2 { class IImage; class TextImage; class Label; }
class BuyPresetWeapon;
class WeaponSet;

void DrawDashedLine( int x0, int y0, int x1, int y1, int dashLen, int gapLen );

struct ImageInfo
{
	vgui2::IImage *image;
	int w;
	int h;
	int x;
	int y;
	int fullW;
	int fullH;

	void FitInBounds(int, int, int, int, bool, int, bool);
	void Paint( void );
};

class WeaponImageInfo
{
	int m_left;
	int m_top;
	int m_wide;
	int m_tall;
	bool m_isPrimary;
	int m_weaponScale;
	int m_ammoScale;
	bool m_needLayout;
	bool m_isCentered;
	ImageInfo m_weapon;
	ImageInfo m_ammo;
	vgui2::TextImage *m_pAmmoText;

public:
	WeaponImageInfo( void );
	~WeaponImageInfo( void );
	void SetBounds(int, int, int, int);
	void SetCentered(bool);
	void SetScaleAt1024(int, int);
	void SetWeapon(const BuyPresetWeapon *, bool, bool);
	void ApplyTextSettings(vgui2::IScheme *, bool);
	void Paint( void );
	void PaintText( void );

private:
	void PerformLayout( void );
};

class ItemImageInfo
{
	int m_left;
	int m_top;
	int m_wide;
	int m_tall;
	int m_count;
	bool m_needLayout;
	ImageInfo m_image;
	vgui2::TextImage *m_pText;

public:
	ItemImageInfo( void );
	~ItemImageInfo( void );
	void SetBounds(int, int, int, int);
	void SetItem(const char *, int);
	void ApplyTextSettings(vgui2::IScheme *, bool);
	void Paint( void );
	void PaintText( void );

private:
	void PerformLayout( void );
};

class WeaponLabel : public vgui2::Panel
{
protected:
	WeaponImageInfo m_weapon;

public:
	WeaponLabel(vgui2::Panel *, const char *);
	virtual ~WeaponLabel( void );
	void SetWeapon(const BuyPresetWeapon *, bool, bool);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PerformLayout( void );
	virtual void Paint( void );
};

class EquipmentLabel : public vgui2::Panel
{
protected:
	ItemImageInfo m_item;

public:
	EquipmentLabel(vgui2::Panel *, const char *, const char *);
	virtual ~EquipmentLabel( void );
	void SetItem(const char *, int);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PerformLayout( void );
	virtual void Paint( void );
};

class BuyPresetEditPanel : public vgui2::EditablePanel
{
protected:
	vgui2::Panel *m_pBgPanel;
	vgui2::Label *m_pTitleLabel;
	vgui2::Label *m_pCostLabel;
	WeaponLabel *m_pPrimaryWeapon;
	WeaponLabel *m_pSecondaryWeapon;
	EquipmentLabel *m_pHEGrenade;
	EquipmentLabel *m_pSmokeGrenade;
	EquipmentLabel *m_pFlashbangs;
	EquipmentLabel *m_pDefuser;
	EquipmentLabel *m_pNightvision;
	EquipmentLabel *m_pArmor;
	int m_baseWide;
	int m_baseTall;
	int m_fallbackIndex;

public:
	BuyPresetEditPanel(vgui2::Panel *, const char *, const char *, int);
	virtual ~BuyPresetEditPanel( void );
	void SetWeaponSet(const WeaponSet *, bool);
	virtual void SetText(const wchar_t *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void OnCommand(const char *);
	virtual void OnSizeChanged(int, int);
	void SetPanelBgColor( Color color ) { if ( m_pBgPanel ) m_pBgPanel->SetBgColor( color ); }

protected:
	void Reset( void );
};

#endif // WEAPONSETLABEL_H
