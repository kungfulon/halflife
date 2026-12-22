#include <VGUI_App.h>
#include <VGUI_Panel.h>
#include <VGUI_TickSignal.h>
#include <VGUI_Scheme.h>
#include <VGUI_SurfaceBase.h>
#include <VGUI_Font.h>

using namespace vgui;

// The Linux key table is never populated. The original character and
// key-name accessors dereference null when reached with a valid output.
static const char *staticKeyTrans[KEY_LAST];

App *App::_instance = null;

App::App()
{
	init();
}

App::App( bool externalMain )
{
	init();
	_externalMain = externalMain;
}

void App::init()
{
	_instance = this;
	_externalMain = false;
	_running = false;
	_keyFocus = null;
	_oldMouseFocus = null;
	_mouseFocus = null;
	_mouseCapture = null;
	_wantedKeyFocus = null;
	_scheme = new Scheme;
	_buildMode = false;
	_wantedBuildMode = false;
	_mouseArenaPanel = null;
	_cursorOveride = null;
	_nextTickMillis = getTimeMillis();
	_minimumTickMillisInterval = 50;
	int i;
	for ( i = 0; i < MOUSE_LAST; i++ )
	{
		_mousePressed[i] = false;
		_mouseDoublePressed[i] = false;
		_mouseDown[i] = false;
		_mouseReleased[i] = false;
	}
	for ( i = 0; i < KEY_LAST; i++ )
	{
		_keyPressed[i] = false;
		_keyTyped[i] = false;
		_keyDown[i] = false;
		_keyReleased[i] = false;
	}
}

void App::externalTick()
{
	internalTick();
}

void App::run()
{
	_running = true;
	while ( _running )
	{
		internalTick();
	}
	setMouseArena( 0, 0, 0, 0, false );
}

void App::start()
{
	if ( !_externalMain )
	{
		run();
		for ( int i = 0; i < _surfaceBaseDar.getCount(); i++ )
		{
			_surfaceBaseDar[i]->setWindowedMode();
		}
	}
}

void App::stop()
{
	_running = false;
}

void App::surfaceBaseCreated( SurfaceBase *surfaceBase )
{
	_surfaceBaseDar.putElement( surfaceBase );
}

void App::surfaceBaseDeleted( SurfaceBase *surfaceBase )
{
	_surfaceBaseDar.removeElement( surfaceBase );
	_mouseFocus = null;
	_mouseCapture = null;
	_keyFocus = null;
}

void App::updateMouseFocus( int x, int y, SurfaceBase *surfaceBase )
{
	if ( _mouseCapture )
	{
		setMouseFocus( _mouseCapture );
		return;
	}
	if ( surfaceBase->isWithin( x, y ) )
	{
		Panel *focus = surfaceBase->getPanel()->isWithinTraverse( x, y );
		if ( focus )
		{
			setMouseFocus( focus );
		}
	}
}

void App::internalCursorMoved( int x, int y, SurfaceBase *surfaceBase )
{
	surfaceBase->getPanel()->localToScreen( x, y );
	if ( _buildMode )
		return;
	updateMouseFocus( x, y, surfaceBase );
	if ( _mouseFocus )
		_mouseFocus->internalCursorMoved( x, y );
}

void App::internalMousePressed( MouseCode code, SurfaceBase *surfaceBase )
{
	_mousePressed[code] = true;
	_mouseDown[code] = true;
	if ( _buildMode )
		return;
	if ( _mouseFocus )
		_mouseFocus->internalMousePressed( code );
}

void App::internalMouseDoublePressed( MouseCode code, SurfaceBase *surfaceBase )
{
	_mouseDoublePressed[code] = true;
	if ( _buildMode )
		return;
	if ( _mouseFocus )
		_mouseFocus->internalMouseDoublePressed( code );
}

void App::internalMouseReleased( MouseCode code, SurfaceBase *surfaceBase )
{
	_mouseReleased[code] = true;
	_mouseDown[code] = false;
	if ( _buildMode )
		return;
	if ( _mouseFocus )
		_mouseFocus->internalMouseReleased( code );
}

void App::internalMouseWheeled( int delta, SurfaceBase *surfaceBase )
{
	if ( _buildMode )
		return;
	if ( _keyFocus )
		_keyFocus->internalMouseWheeled( delta );
}

void App::internalKeyPressed( KeyCode code, SurfaceBase *surfaceBase )
{
	if ( code < 0 || code >= KEY_LAST )
		return;
	_keyPressed[code] = true;
	_keyDown[code] = true;
	if ( _buildMode )
		return;
	if ( _keyFocus )
		_keyFocus->internalKeyPressed( code );
}

void App::internalKeyTyped( KeyCode code, SurfaceBase *surfaceBase )
{
	if ( code < 0 || code >= KEY_LAST )
		return;
	_keyTyped[code] = true;
	if ( _buildMode )
		return;
	if ( _keyFocus )
		_keyFocus->internalKeyTyped( code );
}

void App::internalKeyReleased( KeyCode code, SurfaceBase *surfaceBase )
{
	if ( code < 0 || code >= KEY_LAST )
		return;
	_keyReleased[code] = true;
	_keyDown[code] = false;
	if ( _buildMode )
		return;
	if ( _keyFocus )
		_keyFocus->internalKeyReleased( code );
}

bool App::wasMousePressed( MouseCode code, Panel *panel )
{
	return _mousePressed[code];
}

bool App::wasMouseDoublePressed( MouseCode code, Panel *panel )
{
	return _mouseDoublePressed[code];
}

bool App::isMouseDown( MouseCode code, Panel *panel )
{
	return _mouseDown[code];
}

bool App::wasMouseReleased( MouseCode code, Panel *panel )
{
	return _mouseReleased[code];
}

bool App::wasKeyPressed( KeyCode code, Panel *panel )
{
	if ( panel && panel != _keyFocus )
		return false;
	return _keyPressed[code];
}

bool App::isKeyDown( KeyCode code, Panel *panel )
{
	if ( panel && panel != _keyFocus )
		return false;
	return _keyDown[code];
}

bool App::wasKeyTyped( KeyCode code, Panel *panel )
{
	if ( panel && panel != _keyFocus )
		return false;
	return _keyTyped[code];
}

bool App::wasKeyReleased( KeyCode code, Panel *panel )
{
	if ( panel && panel != _keyFocus )
		return false;
	return _keyReleased[code];
}

void App::addTickSignal( TickSignal *s )
{
	_tickSignalDar.putElement( s );
}

void App::internalTick()
{
	if ( getTimeMillis() < _nextTickMillis )
		return;
	int i;
	platTick();
	int cursorX, cursorY;
	getCursorPos( cursorX, cursorY );

	bool mouseOverAnySurface = false;
	for ( i = 0; i < _surfaceBaseDar.getCount(); i++ )
	{
		updateMouseFocus( cursorX, cursorY, _surfaceBaseDar[i] );
		if ( _surfaceBaseDar[i]->isWithin( cursorX, cursorY ) )
		{
			mouseOverAnySurface = true;
		}
		_surfaceBaseDar[i]->setEmulatedCursorPos( cursorX, cursorY );
	}
	if ( !mouseOverAnySurface )
		setMouseFocus( null );
	if ( _mouseFocus )
		_mouseFocus->internalSetCursor();

	for ( i = 0; i < _tickSignalDar.getCount(); i++ )
		_tickSignalDar[i]->ticked();
	if ( !_keyFocus )
		_surfaceBaseDar[0]->getPanel()->requestFocus();
	if ( _keyFocus )
		_keyFocus->internalKeyFocusTicked();

	for ( i = 0; i < MOUSE_LAST; i++ )
	{
		_mousePressed[i] = false;
		_mouseDoublePressed[i] = false;
		_mouseReleased[i] = false;
	}
	for ( i = 0; i < KEY_LAST; i++ )
	{
		_keyPressed[i] = false;
		_keyTyped[i] = false;
		_keyReleased[i] = false;
	}

	for ( i = 0; i < _surfaceBaseDar.getCount(); i++ )
	{
		if ( _surfaceBaseDar[i]->hasFocus() )
			break;
	}
	if ( i == _surfaceBaseDar.getCount() )
		_wantedKeyFocus = null;
	if ( _keyFocus != _wantedKeyFocus )
	{
		if ( _keyFocus )
		{
			_keyFocus->internalFocusChanged( true );
			_keyFocus->repaint();
		}
		if ( _wantedKeyFocus )
		{
			_wantedKeyFocus->internalFocusChanged( false );
			_wantedKeyFocus->repaint();
		}
	}
	_keyFocus = _wantedKeyFocus;
	_buildMode = _wantedBuildMode;

	for ( i = 0; i < _surfaceBaseDar.getCount(); i++ )
	{
		_surfaceBaseDar[i]->getPanel()->solveTraverse();
		_surfaceBaseDar[i]->applyChanges();
	}

	if ( _mouseArenaPanel )
	{
		SurfaceBase *sur = _mouseArenaPanel->getSurfaceBase();
		if ( sur )
		{
			int x, y, extents[4];
			sur->getPanel()->getPos( x, y );
			_mouseArenaPanel->getAbsExtents( extents[0], extents[1], extents[2], extents[3] );
			internalSetMouseArena( x + extents[0], y + extents[1], x + extents[2], y + extents[3], true );
		}
	}
	_nextTickMillis = getTimeMillis() + _minimumTickMillisInterval;
}

void App::setMouseCapture( Panel *panel )
{
	if ( panel )
	{
		panel->_surfaceBase->enableMouseCapture( true );
	}
	else if ( _mouseCapture )
	{
		_mouseCapture->_surfaceBase->enableMouseCapture( false );
	}
	_mouseCapture = panel;
}

void App::requestFocus( Panel *panel )
{
	_wantedKeyFocus = panel;
}

Panel *App::getFocus()
{
	return _keyFocus;
}

void App::repaintAll()
{
	for ( int i = 0; i < _surfaceBaseDar.getCount(); i++ )
	{
		_surfaceBaseDar[i]->getPanel()->repaintAll();
		_surfaceBaseDar[i]->invalidate( _surfaceBaseDar[i]->getPanel() );
	}
}

void App::setScheme( Scheme *scheme )
{
	if ( scheme )
	{
		_scheme = scheme;
		repaintAll();
	}
}

Scheme *App::getScheme()
{
	return _scheme;
}

void App::enableBuildMode()
{
	_wantedBuildMode = true;
}

char App::getKeyCodeChar( KeyCode code, bool shifted )
{
	if ( !shifted )
		return staticKeyTrans[code][0];
	else
		return staticKeyTrans[code][1];
}

void App::getKeyCodeText( KeyCode code, char *buf, int buflen )
{
	if ( !buf )
		return;
	for ( int i = 0; i < buflen; i++ )
	{
		char ch = staticKeyTrans[code][i + 2];
		buf[i] = ch;
		if ( !ch )
			break;
	}
}

void App::reset()
{
	_mouseArenaPanel = null;
	_tickSignalDar.removeAll();
	_keyFocus = null;
	_mouseFocus = null;
	_mouseCapture = null;
	_wantedKeyFocus = null;
	_buildMode = false;
	_wantedBuildMode = false;
	Font_Reset();
	setScheme( new Scheme );
}

void App::setMouseArena( Panel *panel )
{
	_mouseArenaPanel = panel;
}

void App::setMouseArena( int x0, int y0, int x1, int y1, bool enabled )
{
	setMouseArena( null );
	internalSetMouseArena( x0, y0, x1, y1, enabled );
}

void App::setCursorOveride( Cursor *cursor )
{
	_cursorOveride = cursor;
}

Cursor *App::getCursorOveride()
{
	return _cursorOveride;
}

void App::setMinimumTickMillisInterval( int interval )
{
	_minimumTickMillisInterval = interval;
}

void App::setMouseFocus( Panel *newMouseFocus )
{
	if ( _mouseFocus != newMouseFocus )
	{
		_oldMouseFocus = _mouseFocus;
		_mouseFocus = newMouseFocus;
		if ( _oldMouseFocus )
			_oldMouseFocus->internalCursorExited();
		if ( _mouseFocus )
			_mouseFocus->internalCursorEntered();
	}
}
