#ifndef HL_ENGINE_VGUI_ENGINESURFACE_H
#define HL_ENGINE_VGUI_ENGINESURFACE_H

#include "EngineSurface.h"

class EngineSurfaceRenderPlat;

class EngineSurface : public IEngineSurface
{
	EngineSurfaceRenderPlat *_renderPlat;
	int _drawColor[4];
	int _drawTextColor[4];
	int _drawTextPos[2];
	static EngineSurface *s_pEngineSurface;

public:
	EngineSurface( void );
	virtual ~EngineSurface( void );
	static void freeEngineSurface( void );
	virtual void pushMakeCurrent(int *, int *, int *, bool);
	virtual void popMakeCurrent( void );
	virtual void drawFilledRect(int, int, int, int);
	virtual void drawOutlinedRect(int, int, int, int);
	virtual void drawLine(int, int, int, int);
	virtual void drawPolyLine(int *, int *, int);
	virtual void drawTexturedPolygon(vgui::VGuiVertex *, int);
	virtual void drawSetTextureRGBA(int, const char *, int, int, int, int);
	virtual void drawSetTextureBGRA(int, const char *, int, int, int, int);
	virtual void drawUpdateRegionTextureBGRA(int, int, int, const unsigned char *, int, int);
	virtual void drawSetTexture(int);
	virtual void drawTexturedRect(int, int, int, int);
	virtual void drawTexturedRectAdd(int, int, int, int);
	virtual int createNewTextureID( void );
	virtual void drawSetColor(int, int, int, int);
	virtual void drawSetTextColor(int, int, int, int);
	virtual void drawSetTextPos(int, int);
	virtual void drawGetTextPos(int &, int &);
	virtual void drawPrintChar(int, int, int, int, float, float, float, float);
	virtual void drawPrintCharAdd(int, int, int, int, float, float, float, float);
	virtual void drawSetTextureFile(int, const char *, int, bool);
	virtual void drawGetTextureSize(int, int &, int &);
	virtual int isTextureIdValid(int);
	virtual void drawSetSubTextureRGBA(int, int, int, const unsigned char *, int, int);
	virtual void drawFlushText( void );
	virtual void resetViewPort( void );

private:
	void createRenderPlat( void );
	void deleteRenderPlat( void );
};

static_assert( sizeof( EngineSurface ) == 48, "EngineSurface ABI" );

#endif // HL_ENGINE_VGUI_ENGINESURFACE_H
