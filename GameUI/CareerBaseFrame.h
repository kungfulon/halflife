#ifndef CAREERBASEFRAME_H
#define CAREERBASEFRAME_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Frame.h"
#include "vgui/Dar.h"
#include "vgui_controls/Button.h"
#include "PanelListPanel.h"
namespace vgui2 { class Label; class Button; }

class CCareerPanelListPanel : public CPanelListPanel
{
public:
	CCareerPanelListPanel( vgui2::Panel *parent, const char *panelName, bool inverseButtons ) : CPanelListPanel( parent, panelName, inverseButtons ) {}
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
};

class ColorFade
{
public:
	enum FadeDir
	{
		up = 0,
		down = 1,
		left = 2,
		right = 3,
	};
private:
	Color m_startColor;
	Color m_endColor;
	float m_fadePercent;
	FadeDir m_direction;
public:
	ColorFade(  );
	void SetFade( Color arg1, Color arg2, float arg3, FadeDir arg4 );
	void DrawFade( int arg1, int arg2, int arg3, int arg4 );
};

class CCareerButton : public vgui2::Button
{
protected:
	vgui2::IBorder * m_armedBorder;
	vgui2::IImage * m_image;
	vgui2::TextImage * m_textImage;
	bool m_textFirst;
	int m_textPad;
	int m_imagePad;
	Color m_textNormalColor;
	Color m_textDisabledColor;
public:
	CCareerButton( vgui2::Panel * arg1, const char * arg2, const char * arg3, const char * arg4, bool arg5 );
	virtual void SetArmedBorder( vgui2::IBorder * arg1 );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void Paint(  );
protected:
	virtual vgui2::IBorder * GetBorder( bool arg1, bool arg2, bool arg3, bool arg4 );
};

class CCareerBaseFrame : public vgui2::Frame
{
private:
	enum 
	{
		BACKGROUND_ROWS = 3,
		BACKGROUND_COLUMNS = 4,
	};
	struct bimage_t
	{
	public:
		int imageID;
		int width;
		int height;
	};
protected:
	vgui2::Dar<vgui2::Button*> m_buttons;
	ColorFade m_bgFade;
private:
	vgui2::Label * m_pTitleBackground;
	vgui2::Label * m_pPlayerName;
	vgui2::Label * m_pMissionPackName;
	vgui2::Label * m_pAutosaveNotice;
	float m_autosaveHideTime;
	bool m_showImageBackground;
	bimage_t m_ImageID[3][4];
public:
	CCareerBaseFrame( vgui2::Panel * arg1, const char * arg2, bool arg3 );
	virtual ~CCareerBaseFrame(  );
	virtual void Activate(  );
	virtual void PaintBackground(  );
	virtual void ApplySchemeSettings( vgui2::IScheme * arg1 );
	virtual void PerformLayout(  );
	virtual void ShowAutosaveNotice(  );
	virtual void OnThink(  );
protected:
	void ShowPlayerName( bool show ) { m_pPlayerName->SetVisible( show ); }
	void ShowMissionPackName( bool show ) { m_pMissionPackName->SetVisible( show ); }
	void SetImageBackground( bool arg1 );
private:
	void DrawBackgroundImage(  );
};

#endif // CAREERBASEFRAME_H
