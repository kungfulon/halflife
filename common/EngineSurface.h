#ifndef ENGINESURFACE_H
#define ENGINESURFACE_H

#include "tier1/interface.h"

namespace vgui { class VGuiVertex; }

class IEngineSurface : public IBaseInterface
{
public:
	virtual void pushMakeCurrent(int *, int *, int *, bool) = 0;
	virtual void popMakeCurrent( void ) = 0;
	virtual void drawFilledRect(int, int, int, int) = 0;
	virtual void drawOutlinedRect(int, int, int, int) = 0;
	virtual void drawLine(int, int, int, int) = 0;
	virtual void drawPolyLine(int *, int *, int) = 0;
	virtual void drawTexturedPolygon(vgui::VGuiVertex *, int) = 0;
	virtual void drawSetTextureRGBA(int, const char *, int, int, int, int) = 0;
	virtual void drawSetTexture(int) = 0;
	virtual void drawTexturedRect(int, int, int, int) = 0;
	virtual void drawTexturedRectAdd(int, int, int, int) = 0;
	virtual int createNewTextureID( void ) = 0;
	virtual void drawSetColor(int, int, int, int) = 0;
	virtual void drawSetTextColor(int, int, int, int) = 0;
	virtual void drawSetTextPos(int, int) = 0;
	virtual void drawGetTextPos(int &, int &) = 0;
	virtual void drawPrintChar(int, int, int, int, float, float, float, float) = 0;
	virtual void drawPrintCharAdd(int, int, int, int, float, float, float, float) = 0;
	virtual void drawSetTextureFile(int, const char *, int, bool) = 0;
	virtual void drawGetTextureSize(int, int &, int &) = 0;
	virtual int isTextureIdValid(int) = 0;
	virtual void drawSetSubTextureRGBA(int, int, int, const unsigned char *, int, int) = 0;
	virtual void drawFlushText( void ) = 0;
	virtual void resetViewPort( void ) = 0;
	virtual void drawSetTextureBGRA(int, const char *, int, int, int, int) = 0;
	virtual void drawUpdateRegionTextureBGRA(int, int, int, const unsigned char *, int, int) = 0;
};

#endif // ENGINESURFACE_H
