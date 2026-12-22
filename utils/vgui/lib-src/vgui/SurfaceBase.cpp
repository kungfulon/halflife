#include <VGUI_SurfaceBase.h>
#include <VGUI_App.h>
#include <VGUI_Panel.h>
#include <VGUI_ImagePanel.h>
#include <VGUI_Cursor.h>
#include <stdio.h>
#include <string.h>

using namespace vgui;

namespace
{
class FakeImagePanel : public ImagePanel
{
public:
	FakeImagePanel() : ImagePanel( null ) {}
	virtual bool isWithin( int x, int y )
	{
		return false;
	}
};
} // namespace
SurfaceBase::SurfaceBase( Panel *embeddedPanel )
{
	_embeddedPanel = embeddedPanel;
	_needsSwap = true;
	_emulatedCursor = new FakeImagePanel;
	_emulatedCursor->setVisible( false );
	_currentCursor = null;
	_embeddedPanel->setSurfaceBaseTraverse( this );
	App::getInstance()->surfaceBaseCreated( this );
	_emulatedCursor->setParent( _embeddedPanel );
}

SurfaceBase::~SurfaceBase()
{
	App::getInstance()->surfaceBaseDeleted( this );
}

Panel *SurfaceBase::getPanel()
{
	return _embeddedPanel;
}

void SurfaceBase::requestSwap()
{
	_needsSwap = true;
}

void SurfaceBase::resetModeInfo()
{
	_modeInfoDar.removeAll();
}

int SurfaceBase::getModeInfoCount()
{
	return _modeInfoDar.getCount();
}

bool SurfaceBase::getModeInfo( int index, int &wide, int &tall, int &bpp )
{
	if ( index < 0 || index >= _modeInfoDar.getCount() )
		return false;
	sscanf( _modeInfoDar[index], "%dx%dx%d", &wide, &tall, &bpp );
	return true;
}

void SurfaceBase::addModeInfo( int wide, int tall, int bpp )
{
	char buf[256];
	sprintf( buf, "%dx%dx%d", wide, tall, bpp );
	char *buf2 = strdup( buf );
	_modeInfoDar.addElement( buf2 );
}

App *SurfaceBase::getApp()
{
	return App::getInstance();
}

void SurfaceBase::setEmulatedCursorVisible( bool state )
{
	_emulatedCursor->setVisible( state );
}

void SurfaceBase::setEmulatedCursorPos( int x, int y )
{
	getPanel()->removeChild( _emulatedCursor );
	getPanel()->addChild( _emulatedCursor );
	getPanel()->screenToLocal( x, y );
	if ( _currentCursor && !_emulatedCursor->isVisible() )
	{
		int hx, hy;
		_currentCursor->getHotspot( hx, hy );
		x -= hx;
		y -= hy;
	}
	_emulatedCursor->setPos( x, y );
}
