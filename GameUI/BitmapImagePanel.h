#ifndef GAMEUI_BITMAPIMAGEPANEL_H
#define GAMEUI_BITMAPIMAGEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"

class CBitmapImagePanel : public vgui2::Panel
{
private:
	bool m_bUploaded;
	int m_nTextureId;
	char m_szTexture[128];
public:
	CBitmapImagePanel( vgui2::Panel *parent, const char *panelName, const char *filename );
	virtual void PaintBackground();
	virtual void setTexture( const char *filename );
	virtual void forceReload();
private:
	void forceUpload();
};

#endif // GAMEUI_BITMAPIMAGEPANEL_H
