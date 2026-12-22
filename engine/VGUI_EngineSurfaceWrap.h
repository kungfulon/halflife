#ifndef HL_ENGINE_VGUI_ENGINESURFACEWRAP_H
#define HL_ENGINE_VGUI_ENGINESURFACEWRAP_H

#include "VGUI_SurfaceBase.h"
#include "EngineSurface.h"

namespace vgui { class BitmapTGA; }

class EngineSurfaceWrap : public vgui::SurfaceBase
{
	vgui::BitmapTGA *_emulatedMouseImage;
	IEngineSurface *_engineSurface;
	bool _cursorLocked;

public:
	EngineSurfaceWrap(vgui::Panel *, IEngineSurface *);
	~EngineSurfaceWrap( void );
	virtual void AppHandler(void *, void *);
	virtual void setCursor(vgui::Cursor *);
	virtual void lockCursor( void );
	virtual void unlockCursor( void );
	virtual void pushMakeCurrent(vgui::Panel *, bool);
	virtual void popMakeCurrent(vgui::Panel *);
	virtual void setTitle(const char *);
	virtual bool setFullscreenMode(int, int, int);
	virtual void setWindowedMode( void );
	virtual void setAsTopMost(bool);
	virtual bool hasFocus( void );
	virtual bool isWithin(int, int);
	virtual void createPopup(vgui::Panel *);
	virtual void invalidate(vgui::Panel *);
	virtual void drawPrintText(const char *, int);
	virtual void drawSetTextFont(vgui::Font *);
	virtual void enableMouseCapture(bool);
	virtual void swapBuffers( void );
	virtual void applyChanges( void );
	virtual void drawFilledRect(int, int, int, int);
	virtual void drawOutlinedRect(int, int, int, int);
	virtual void drawLine(int, int, int, int);
	virtual void drawPolyLine(int *, int *, int);
	virtual void drawTexturedPolygon(vgui::VGuiVertex *, int);
	virtual void drawSetTextureRGBA(int, const char *, int, int);
	virtual void drawSetTextureBGRA(int, const char *, int, int, int, int);
	virtual void drawUpdateRegionTextureBGRA(int, int, int, const unsigned char *, int, int);
	virtual void drawSetTexture(int);
	virtual void drawTexturedRect(int, int, int, int);
	virtual int createNewTextureID( void );
	virtual void drawSetColor(int, int, int, int);
	virtual void drawSetTextColor(int, int, int, int);
	virtual void drawSetTextPos(int, int);
	virtual void drawGetTextPos(int &, int &);
	virtual void drawPrintChar(int, int, int, int, float, float, float, float);
	virtual void drawPrintCharAdd(int, int, int, int, float, float, float, float);
	virtual void GetMousePos(int &, int &);
};

static_assert( sizeof( EngineSurfaceWrap ) == 48, "EngineSurfaceWrap ABI" );

#endif // HL_ENGINE_VGUI_ENGINESURFACEWRAP_H
