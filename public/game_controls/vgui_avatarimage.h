#ifndef VGUI_AVATARIMAGE_H
#define VGUI_AVATARIMAGE_H

#include <math.h>
#include "steam/isteamfriends.h"
#include "steam/isteamutils.h"
#include "vgui/IImage.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/PanelMessageMap.h"

#ifndef vgui
namespace vgui = vgui2;
#endif

class CAvatarImage : public vgui2::IImage
{
	Color m_Color;
	int m_iTextureID;
	int m_nX;
	int m_nY;
	int m_nWide;
	int m_nTall;
	int m_targetFriendImageWide;
	int m_targetBlockedWide;
	int m_targetBlockedXInset;
	int m_targetBlockedYInset;
	int m_targetAvatarXInset;
	bool m_bAdditive;
	bool m_bValid;
	bool m_bBlockedFriend;
	bool m_bFriend;
	int m_iAvatarWidth;
	int m_iAvatarHeight;
	CSteamID m_SteamID;
	vgui2::IImage *m_pBlockedImage;
	vgui2::IImage *m_pFriendImage;

public:
	CAvatarImage(vgui2::IImage *, vgui2::IImage *);
	bool SetAvatarSteamID(CSteamID);
	void UpdateFriendStatus( void );
	void ClearAvatarSteamID( void );
	virtual void Paint( void );
	virtual void SetPos( int x, int y )
	{
		m_nX = x;
		m_nY = y;
	}

	virtual void GetContentSize( int &wide, int &tall )
	{
		wide = m_nWide;
		tall = m_nTall;
	}

	virtual void GetSize( int &wide, int &tall ) { GetContentSize( wide, tall ); }

	virtual void SetSize( int wide, int tall )
	{
		m_nWide = wide;
		m_nTall = tall;
	}

	virtual void SetAdditive( bool bAdditive ) { m_bAdditive = bAdditive; }

	void SetAvatarSize( int wide, int tall )
	{
		const int baseFriendImageWide = 20;
		const int baseBlockedWide = 12;
		const int baseAvatarWide = 32;
		const int baseBlockedXInset = 2;
		const int baseBlockedYInset = 10;
		const int baseAvatarXInset = 16;

		m_iAvatarWidth = wide;
		m_iAvatarHeight = tall;
		double flImageScale = (double)wide / baseAvatarWide;
		m_targetFriendImageWide = (int)( flImageScale * baseFriendImageWide );
		m_targetBlockedWide = (int)( flImageScale * baseBlockedWide );
		m_targetBlockedXInset = (int)( flImageScale * baseBlockedXInset );
		m_targetBlockedYInset = (int)ceil( flImageScale * baseBlockedYInset );
		m_targetAvatarXInset = (int)( flImageScale * baseAvatarXInset );
		SetSize( m_iAvatarWidth + m_targetAvatarXInset + 5, m_iAvatarHeight );
	}

	virtual void SetColor( Color col ) { m_Color = col; }
	bool IsValid() { return m_bValid; }
	int GetWide() { return m_nWide; }

protected:
	void InitFromRGBA(const unsigned char *, int, int);
};

class CAvatarImagePanel : public vgui2::ImagePanel
{
public:
	DECLARE_CLASS_SIMPLE( CAvatarImagePanel, vgui::ImagePanel );

	CAvatarImagePanel(vgui2::Panel *, const char *);
	void SetPlayer(int, vgui2::IImage *, vgui2::IImage *);
	virtual void PaintBackground( void );
	bool IsValid( void );
};

#endif // VGUI_AVATARIMAGE_H
