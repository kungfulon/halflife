#include <VGUI_Surface.h>
#include <VGUI_Panel.h>
#include <VGUI_Font.h>
#include <VGUI_Cursor.h>
#include <VGUI_Bitmap.h>
#include <VGUI_ImagePanel.h>
#include <vgui_linux.h>

using namespace vgui;

// Platform hooks in the supplied Linux module are largely inactive.
static int staticKeyTrans[256];
namespace
{
class Texture
{
public:
	int _id;
	int _wide;
	int _tall;
	void *_dib;
};
} // namespace
static int staticTextureCount;
static Texture staticTexture[128];
static Texture *staticTextureCurrent;

static Texture *staticGetTextureById( int id )
{
	if ( staticTextureCurrent && id == staticTextureCurrent->_id )
		return staticTextureCurrent;
	for ( int i = 0; i < staticTextureCount; i++ )
	{
		if ( id == staticTexture[i]._id )
			return &staticTexture[i];
	}
	return null;
}

bool Surface::createPlat()
{
	return true;
}

void Surface::drawSetColor( int r, int g, int b, int a ) {}
void Surface::drawFilledRect( int x0, int y0, int x1, int y1 ) {}
void Surface::drawSetTextColor( int r, int g, int b, int a ) {}

bool Surface::recreateContext()
{
	int wide, tall;
	getPanel()->getSize( wide, tall );
	return true;
}

void Surface::drawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	drawFilledRect( x0, y0, x1, y0 + 1 );
	drawFilledRect( x0, y1 - 1, x1, y1 );
	drawFilledRect( x0, y0 + 1, x0 + 1, y1 - 1 );
	drawFilledRect( x1 - 1, y0 + 1, x1, y1 - 1 );
}

void Surface::drawPrintText( const char *text, int textLen ) {}

int Surface::createNewTextureID()
{
	static int staticBindIndex = 2700;
	return staticBindIndex++;
}

void Surface::drawSetTextureRGBA( int id, const char *rgba, int wide, int tall )
{
	Texture *texture = staticGetTextureById( id );
	if ( !texture )
	{
		if ( staticTextureCount < 128 )
		{
			texture = &staticTexture[staticTextureCount++];
			texture->_id = id;
		}
	}
}

void Surface::drawSetTexture( int id )
{
	Texture *texture = staticGetTextureById( id );
	staticTextureCurrent = texture;
}

void Surface::drawTexturedRect( int x0, int y0, int x1, int y1 ) {}

void Surface::pushMakeCurrent( Panel *panel, bool useInsets )
{
	int inset[4];
	panel->getInset( inset[0], inset[1], inset[2], inset[3] );
	if ( !useInsets )
	{
		inset[0] = inset[1] = inset[2] = inset[3] = 0;
	}
	int absThis[4];
	getPanel()->getAbsExtents( absThis[0], absThis[1], absThis[2], absThis[3] );
	int absPanel[4];
	panel->getAbsExtents( absPanel[0], absPanel[1], absPanel[2], absPanel[3] );
	int clipRect[4];
	panel->getClipRect( clipRect[0], clipRect[1], clipRect[2], clipRect[3] );
}

void Surface::popMakeCurrent( Panel *panel ) {}
void Surface::invalidate( Panel *panel ) {}

void Surface::setCursor( Cursor *cursor )
{
	_currentCursor = cursor;
	if ( cursor )
	{
		_emulatedCursor->setImage( cursor->getBitmap() );
		cursor->getDefaultCursor();
	}
	else
	{
		_emulatedCursor->setImage( null );
	}
}

void Surface::drawSetTextFont( Font *font )
{
	if ( font )
		font->_plat->drawSetTextFont( _plat );
}

void Surface::enableMouseCapture( bool state ) {}
void Surface::setTitle( const char *title ) {}

bool Surface::hasFocus()
{
	return true;
}

int Surface::getModeInfoCount()
{
	resetModeInfo();
	addModeInfo( 640, 480, 16 );
	addModeInfo( 800, 600, 16 );
	return SurfaceBase::getModeInfoCount();
}

bool Surface::setFullscreenMode( int wide, int tall, int bpp )
{
	if ( _plat->isFullscreen && _plat->fullscreenInfo[0] == wide && _plat->fullscreenInfo[1] == tall &&
	     _plat->fullscreenInfo[2] == bpp )
		return true;
	if ( _modeInfoDar.getCount() == 0 )
		getModeInfoCount();
	return false;
}

void Surface::applyChanges() {}
void Surface::swapBuffers() {}

void Surface::setWindowedMode() {}

void Surface::drawSetTextPos( int x, int y ) {}

void Surface::setAsTopMost( bool state ) {}

bool Surface::isWithin( int x, int y )
{
	// The original Linux stub returns without setting a result.
}
