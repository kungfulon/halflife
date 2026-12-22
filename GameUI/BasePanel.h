#ifndef GAMEUI_BASEPANEL_H
#define GAMEUI_BASEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "UtlVector.h"

class CBasePanel : public vgui2::Panel
{
public:
	enum EBackgroundState
	{
		BACKGROUND_NONE = 0,
		BACKGROUND_BLACK,
		BACKGROUND_DESKTOPIMAGE,
		BACKGROUND_LOADING,
		BACKGROUND_LOADINGTRANSITION,
		BACKGROUND_CAREERLOAD
	};
private:
	struct bimage_t
	{
		int imageID;
		int x;
		int y;
		int width;
		int height;
		bool scaled;
		bool fit;
	};
	EBackgroundState m_eBackgroundState;
	CUtlVector<bimage_t> m_ImageID;
	int m_iBaseResX;
	int m_iBaseResY;
public:
	CBasePanel();
	virtual void OnChildAdded( vgui2::VPANEL child );
	virtual void PaintBackground();
	virtual vgui2::VPANEL IsWithinTraverse( int x, int y, bool traversePopups );
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
	void SetBackgroundRenderState( EBackgroundState state );
private:
	void DrawBackgroundImage();
};

#endif // GAMEUI_BASEPANEL_H
