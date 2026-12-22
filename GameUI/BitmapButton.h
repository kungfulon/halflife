#ifndef GAMEUI_BITMAPBUTTON_H
#define GAMEUI_BITMAPBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Button.h"

class CBitmapButton : public vgui2::Button
{
public:
	CBitmapButton( vgui2::Panel *parent, const char *panelName, const char *text,
		const char *normalImage, const char *armedImage, const char *clickedImage, const char *disabledImage );
	virtual void PaintBackground();
	virtual void DrawFocusBorder( int tx0, int ty0, int tx1, int ty1 ) {}
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
	virtual void OnThink();
	void Flash();
private:
	enum { IMAGE_NORMAL, IMAGE_ARMED, IMAGE_CLICKED, IMAGE_DISABLED, IMAGE_MAX };
	struct bimage_t
	{
		int imageID;
		int width;
		int height;
	};
	bimage_t m_ImageID[4];
	float m_interval;
	float m_lastTransition;
	int m_transitionsLeft;
	bool m_shouldFlash;
	bool m_isFlashColor;
	int m_totalTransitions;
};

#endif // GAMEUI_BITMAPBUTTON_H
