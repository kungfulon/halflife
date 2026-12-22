#ifndef GAMEUI_IMAGEBUTTON_H
#define GAMEUI_IMAGEBUTTON_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Button.h"

class CImageButton : public vgui2::Button
{
public:
	CImageButton( vgui2::Panel *parent, const char *panelName, const char *text );
	virtual void PaintBackground();
	virtual void SetTexture( const char *filename );
	virtual void ForceReload();
	void SetImagePadding( int pad );
	void SetFillPadding( int pad );
	virtual Color GetImageColor();
protected:
	bool m_bUploaded;
	int m_nTextureId;
	char m_szTexture[128];
	int m_padImage;
	int m_padFill;
	virtual void ForceUpload();
};

#endif // GAMEUI_IMAGEBUTTON_H
