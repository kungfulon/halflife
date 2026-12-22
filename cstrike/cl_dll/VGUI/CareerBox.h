#ifndef CAREERBOX_H
#define CAREERBOX_H

#include "vgui_controls/Frame.h"
#include "vgui_controls/Label.h"
#include "buy_presets.h"

namespace vgui2
{
	class Button;
	class CBitmapImagePanel;
	class ComboBox;
	class Label;
	class TextEntry;
}

class BuyPresetListBox;
class EquipmentLabel;
typedef void TextEntryCallback( vgui2::TextEntry * );

class CCareerBaseBox : public vgui2::Frame
{
	vgui2::Button *m_pOkButton;
	vgui2::CBitmapImagePanel *m_pTopLeftPanel;
	vgui2::CBitmapImagePanel *m_pTopRightPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightPanel;
	vgui2::CBitmapImagePanel *m_pTopLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pTopRightBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightBorderPanel;
	Color m_bgColor;
	Color m_borderColor;
	vgui2::Label *m_pTextLabel;
	vgui2::Panel *m_pGapPanel;
	vgui2::CBitmapImagePanel *m_pIconPanel;

protected:
	static CCareerBaseBox *s_currentBox;
	bool m_shouldAutoClose;

public:
	CCareerBaseBox(vgui2::Panel *, const char *, bool);
	virtual ~CCareerBaseBox( void );
	virtual void ShowWindow( void );
	virtual void DoModal( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void PaintBackground( void );
	virtual void Paint( void );
	virtual void PerformLayout( void );
	virtual void OnClose( void );
	virtual void OnCommand(const char *);
	void SetLabelText(const wchar_t *);
	void SetLabelText(const char *);
	static void CloseOpenBoxes(bool);
	static void BringToFront( void );
	static void UndoModal( void );
	virtual void ActivateBuildMode( void );
	void SetAutoClose( bool state ) { m_shouldAutoClose = state; }
	void FriendLoadResources(const char *);
	static bool IsBoxOpen( void ) { return s_currentBox != NULL; }

protected:
	virtual void OnKeyCodeTyped(vgui2::KeyCode);
	void SetLabelVisible( bool visible ) { m_pTextLabel->SetVisible( visible ); }
};

class CCareerQueryBox : public CCareerBaseBox
{
public:
	CCareerQueryBox(const char *, const char *, const char *, vgui2::Panel *);
	CCareerQueryBox(const wchar_t *, const wchar_t *, const char *, vgui2::Panel *);
	CCareerQueryBox(vgui2::Panel *, const char *);
	virtual ~CCareerQueryBox( void );
};

class CCareerTextEntryBox : public CCareerBaseBox
{
	vgui2::TextEntry *m_pEntry;
	char *m_command;
	TextEntryCallback *m_callback;

public:
	CCareerTextEntryBox(vgui2::Panel *, const char *, const char *, const char *, TextEntryCallback *);
	virtual void ShowWindow( void );
	virtual ~CCareerTextEntryBox( void );
	void SetCommand(const char *);
	void SetCallback(TextEntryCallback *);
	vgui2::TextEntry *GetTextEntry( void ) { return m_pEntry; }

protected:
	virtual void OnCommand(const char *);
	virtual void OnKeyCodeTyped(vgui2::KeyCode);
};

class CWeaponSelectBox : public CCareerBaseBox
{
	vgui2::ComboBox *m_pClips;
	vgui2::Label *m_pBullets;
	WeaponSet *m_pWeaponSet;
	bool m_isSecondary;
	BuyPresetListBox *m_pListBox;
	int m_numWeapons;
	WeaponIdType *m_weaponIDs;

public:
	CWeaponSelectBox(vgui2::Panel *, WeaponSet *, bool);
	virtual ~CWeaponSelectBox( void );
	virtual void ActivateBuildMode( void );
	void UpdateClips( void );

protected:
	virtual void OnCommand(const char *);
	virtual void ApplySchemeSettings(vgui2::IScheme *);

private:
	void PopulateControls( void );
	void SetClipsVisible(bool);
	WeaponIdType GetSelectedWeaponID( void );
};

class CBaseSelectBox : public CCareerBaseBox
{
public:
	CBaseSelectBox( vgui2::Panel *parent, const char *panelName, bool loadResources )
		: CCareerBaseBox( parent, panelName, loadResources ) {}
	virtual void OnControlChanged( void ) = 0;
};

class CGrenadeSelectBox : public CBaseSelectBox
{
	WeaponSet *m_pWeaponSet;
	vgui2::ComboBox *m_pHEGrenade;
	EquipmentLabel *m_pHEGrenadeImage;
	vgui2::Label *m_pHELabel;
	vgui2::ComboBox *m_pSmokeGrenade;
	EquipmentLabel *m_pSmokeGrenadeImage;
	vgui2::Label *m_pSmokeLabel;
	vgui2::ComboBox *m_pFlashbangs;
	EquipmentLabel *m_pFlashbangImage;
	vgui2::Label *m_pFlashLabel;

public:
	CGrenadeSelectBox(vgui2::Panel *, WeaponSet *);
	virtual void OnControlChanged( void );

private:
	virtual void OnCommand(const char *);
};

class CEquipmentSelectBox : public CBaseSelectBox
{
	WeaponSet *m_pWeaponSet;
	vgui2::ComboBox *m_pKevlar;
	vgui2::Label *m_pKevlarLabel;
	EquipmentLabel *m_pKevlarImage;
	vgui2::ComboBox *m_pHelmet;
	vgui2::Label *m_pHelmetLabel;
	EquipmentLabel *m_pHelmetImage;
	vgui2::ComboBox *m_pDefuser;
	vgui2::Label *m_pDefuserLabel;
	EquipmentLabel *m_pDefuserImage;
	vgui2::ComboBox *m_pNightvision;
	vgui2::Label *m_pNightvisionLabel;
	EquipmentLabel *m_pNightvisionImage;

public:
	CEquipmentSelectBox(vgui2::Panel *, WeaponSet *);
	virtual void OnControlChanged( void );

private:
	virtual void OnCommand(const char *);
};

#endif // CAREERBOX_H
