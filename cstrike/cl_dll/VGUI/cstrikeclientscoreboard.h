#ifndef CSTRIKECLIENTSCOREBOARD_H
#define CSTRIKECLIENTSCOREBOARD_H

#include "game_controls/ClientScoreBoardDialog.h"
#include "cvardef.h"

namespace vgui2 { class CBitmapImagePanel; class Label; }

class CCSClientScoreBoardDialog : public CClientScoreBoardDialog
{
	vgui2::CBitmapImagePanel *m_pTopLeftPanel;
	vgui2::CBitmapImagePanel *m_pTopRightPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightPanel;
	vgui2::CBitmapImagePanel *m_pTopLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pTopRightBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomLeftBorderPanel;
	vgui2::CBitmapImagePanel *m_pBottomRightBorderPanel;
	Color m_careerBgColor;
	Color m_borderColor;
	vgui2::Label *m_pTaskLabel;
	vgui2::Panel *m_pIGA;
	vgui2::ImageList *m_pImageList;
	struct Avatars
	{
		int m_iAvatar;
		int m_iImageList;
	};
	Avatars m_iImageAvatars[65];
	int m_iPlayersToShow;
	cvar_t *m_pShowHealth;
	bool m_bHealthColumnEnabled;
	bool m_bHealthUpdateReceived;
	cvar_t *m_pShowMoney;
	bool m_bMoneyColumnEnabled;
	bool m_bMoneyUpdateReceived;
	cvar_t *m_pShortHeaders;
	bool m_bShortHeaders;
	cvar_t *m_pShowAvatars;
	bool m_bAvatarColumnEnabled;
	int m_nAvatarColumnWidth;

public:
	CCSClientScoreBoardDialog(vgui2::Panel *);
	virtual ~CCSClientScoreBoardDialog( void );

protected:
	virtual void InitScoreboardSections( void );
	virtual void DeathMsg(int, int);
	virtual void UpdateTeamInfo( void );
	virtual bool GetPlayerScoreInfo(int, KeyValues *);
	virtual void UpdatePlayerInfo( void );
	virtual Color GetTeamColor(int);
	virtual void PaintBackground( void );
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	virtual void Update(const char *, bool, bool);
	virtual void UpdatePlayerAvatar(int, KeyValues *);

private:
	virtual void AddHeader( void );
	virtual void AddSection(int, int);
	bool ShowAvatars( void );
	void UpdateHeaders( void );
	void UpdateColumnInAllSections(const char *, const wchar_t *, int, bool);
	void UpdateOptionalColumns( void );
	const wchar_t *GetHealthHeader( void );
	const wchar_t *GetMoneyHeader( void );
	const wchar_t *GetScoreHeader( void );
	const wchar_t *GetDeathHeader( void );
	const wchar_t *GetPingHeader( void );
	int GetHeaderWidth(int, int);
	int GetHeaderWidthNoScale(int, int);
	int GetNameHeaderWidth( void );
	int GetAvatarHeightForScreenHeight(int);
	int GetAvatarWidthForScreenHeight( void );
	int GetAvatarHeaderWidth( void );
};

#endif // CSTRIKECLIENTSCOREBOARD_H
