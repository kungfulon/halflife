#include <VGUI_Panel.h>
#include "../../../../common/compiler.h"
#include <VGUI_App.h>
#include <VGUI_SurfaceBase.h>
#include <VGUI_Border.h>
#include <VGUI_Layout.h>
#include <VGUI_FocusNavGroup.h>
#include <VGUI_BuildGroup.h>
#include <VGUI_TreeFolder.h>
#include <VGUI_Label.h>
#include <VGUI_FocusChangeSignal.h>
#include <VGUI_InputSignal.h>
#include <stdio.h>

using namespace vgui;

void Panel::init( int x, int y, int wide, int tall )
{
	_pos[0] = x;
	_pos[1] = y;
	_size[0] = wide;
	_size[1] = tall;
	_loc[0] = 0;
	_loc[1] = 0;
	_needsRepaint = false;
	_parent = null;
	_surfaceBase = null;
	_visible = true;
	_minimumSize[0] = 0;
	_minimumSize[1] = 0;
	_cursor = null;
	_schemeCursor = Scheme::scu_arrow;
	_layout = null;
	_needsLayout = true;
	_focusNavGroup = null;
	_border = null;
	_buildGroup = null;
	_enabled = true;
	_layoutInfo = null;
	_paintBorderEnabled = true;
	_paintBackgroundEnabled = true;
	_paintEnabled = true;
	setFgColor( Scheme::sc_black );
	setBgColor( Scheme::sc_secondary3 );
	setAutoFocusNavEnabled( true );
}

Panel::Panel( int x, int y, int wide, int tall )
{
	init( x, y, wide, tall );
}

Panel::Panel()
{
	init( 0, 0, 64, 64 );
}

void Panel::setPos( int x, int y )
{
	_pos[0] = x;
	_pos[1] = y;
}

void Panel::getPos( int &x, int &y )
{
	x = _pos[0];
	y = _pos[1];
}

void Panel::setSize( int wide, int tall )
{
	if ( wide < _minimumSize[0] )
		wide = _minimumSize[0];
	if ( tall < _minimumSize[1] )
		tall = _minimumSize[1];
	_size[0] = wide;
	_size[1] = tall;
}

void Panel::getSize( int &wide, int &tall )
{
	wide = _size[0];
	tall = _size[1];
}

void Panel::setBounds( int x, int y, int wide, int tall )
{
	setPos( x, y );
	setSize( wide, tall );
}

void Panel::getBounds( int &x, int &y, int &wide, int &tall )
{
	x = _pos[0];
	y = _pos[1];
	wide = _size[0];
	tall = _size[1];
}

Panel *Panel::getParent()
{
	return _parent;
}

void Panel::setVisible( bool state )
{
	_visible = state;
}

bool Panel::isVisible()
{
	return _visible;
}

bool Panel::isVisibleUp()
{
	Panel *trav = this;
	while ( trav )
	{
		if ( !trav->_visible )
			return false;
		trav = trav->getParent();
	}
	return true;
}

void Panel::repaint()
{
	_needsRepaint = true;
	if ( _surfaceBase )
	{
		_surfaceBase->_needsSwap = true;
		_surfaceBase->invalidate( this );
	}
	for ( int i = 0; i < _repaintSignalDar.getCount(); i++ )
	{
		_repaintSignalDar[i]->panelRepainted( this );
	}
}

void Panel::repaintAll()
{
	_surfaceBase->getPanel()->repaint();
}

void Panel::solveTraverse()
{
	if ( !_visible )
		return;
	solve();
	if ( _needsLayout )
		internalPerformLayout();
	solve();
	for ( int i = 0; i < _childDar.getCount(); i++ )
	{
		_childDar[i]->solveTraverse();
	}
}

void Panel::solve()
{
	_loc[0] = _pos[0];
	_loc[1] = _pos[1];
	if ( _parent )
	{
		int pinset[4];
		_parent->getInset( pinset[0], pinset[1], pinset[2], pinset[3] );
		_loc[0] += _parent->_loc[0] + pinset[0];
		_loc[1] += _parent->_loc[1] + pinset[1];
	}
	_clipRect[0] = _loc[0];
	_clipRect[1] = _loc[1];
	_clipRect[2] = _loc[0] + _size[0];
	_clipRect[3] = _loc[1] + _size[1];
	if ( _parent )
	{
		if ( _clipRect[0] < _parent->_clipRect[0] )
			_clipRect[0] = _parent->_clipRect[0];
		if ( _clipRect[1] < _parent->_clipRect[1] )
			_clipRect[1] = _parent->_clipRect[1];
		if ( _clipRect[2] > _parent->_clipRect[2] )
			_clipRect[2] = _parent->_clipRect[2];
		if ( _clipRect[3] > _parent->_clipRect[3] )
			_clipRect[3] = _parent->_clipRect[3];
	}
}

void Panel::paintTraverse()
{
	paintTraverse( _needsRepaint );
}

void Panel::paintTraverse( bool repaint )
{
	if ( !_visible )
		return;
	if ( _needsRepaint )
		repaint = true;
	_needsRepaint = false;
	if ( _clipRect[2] <= _clipRect[0] || _clipRect[3] <= _clipRect[1] )
		repaint = false;
	if ( repaint && ( _paintBorderEnabled || _paintBackgroundEnabled || _paintEnabled ) )
	{
		_surfaceBase->pushMakeCurrent( this, true );
		if ( _border && _paintBorderEnabled )
			_border->doPaint( this );
		if ( _paintBackgroundEnabled )
			paintBackground();
		if ( _paintEnabled )
			paint();
		_surfaceBase->popMakeCurrent( this );
	}
	for ( int i = 0; i < _childDar.getCount(); i++ )
	{
		_childDar[i]->paintTraverse( repaint );
	}
	if ( repaint )
	{
		if ( isBuildGroupEnabled() && hasFocus() )
		{
			_surfaceBase->pushMakeCurrent( this, false );
			paintBuildOverlay();
			_surfaceBase->popMakeCurrent( this );
		}
	}
	if ( _surfaceBase->_needsSwap && _surfaceBase->getPanel() == this )
	{
		_surfaceBase->_needsSwap = false;
		_surfaceBase->swapBuffers();
	}
}

void Panel::paintBackground()
{
	int wide, tall, r, g, b, a;
	getPaintSize( wide, tall );
	getBgColor( r, g, b, a );
	drawSetColor( r, g, b, a );
	drawFilledRect( 0, 0, wide, tall );
}

void Panel::paint() {}

void Panel::paintBuildOverlay()
{
	int wide, tall;
	getSize( wide, tall );
	drawSetColor( Scheme::sc_black );
	drawFilledRect( 0, 0, wide, 2 );
	drawFilledRect( 0, tall - 2, wide, tall );
	drawFilledRect( 0, 2, 2, tall - 2 );
	drawFilledRect( wide - 2, 2, wide, tall - 2 );
}

void Panel::drawSetColor( Scheme::SchemeColor sc )
{
	Scheme *scheme = getApp()->getScheme();
	drawSetColor( scheme->_color[sc][0], scheme->_color[sc][1], scheme->_color[sc][2], scheme->_color[sc][3] );
}

void Panel::drawSetColor( int r, int g, int b, int a )
{
	_surfaceBase->drawSetColor( r, g, b, a );
}

void Panel::drawFilledRect( int x0, int y0, int x1, int y1 )
{
	_surfaceBase->drawFilledRect( x0, y0, x1, y1 );
}

void Panel::drawOutlinedRect( int x0, int y0, int x1, int y1 )
{
	_surfaceBase->drawOutlinedRect( x0, y0, x1, y1 );
}

void Panel::drawSetTextFont( Scheme::SchemeFont sf )
{
	Scheme *scheme = getApp()->getScheme();
	drawSetTextFont( scheme->_font[sf] );
}

void Panel::drawSetTextFont( Font *font )
{
	_surfaceBase->drawSetTextFont( font );
}

void Panel::drawSetTextColor( Scheme::SchemeColor sc )
{
	Scheme *scheme = getApp()->getScheme();
	drawSetTextColor( scheme->_color[sc][0], scheme->_color[sc][1], scheme->_color[sc][2], scheme->_color[sc][3] );
}

void Panel::drawSetTextColor( int r, int g, int b, int a )
{
	_surfaceBase->drawSetTextColor( r, g, b, a );
}

void Panel::drawSetTextPos( int x, int y )
{
	_surfaceBase->drawSetTextPos( x, y );
}

void Panel::drawPrintText( const char *str, int strlen )
{
	_surfaceBase->drawPrintText( str, strlen );
}

void Panel::drawPrintText( int x, int y, const char *str, int strlen )
{
	_surfaceBase->drawSetTextPos( x, y );
	_surfaceBase->drawPrintText( str, strlen );
}

void Panel::drawPrintChar( char ch )
{
	_surfaceBase->drawPrintText( &ch, 1 );
}

void Panel::drawPrintChar( int x, int y, char ch )
{
	_surfaceBase->drawSetTextPos( x, y );
	_surfaceBase->drawPrintText( &ch, 1 );
}

void Panel::drawSetTextureRGBA( int id, const char *rgba, int wide, int tall )
{
	if ( _surfaceBase )
		_surfaceBase->drawSetTextureRGBA( id, rgba, wide, tall );
}

void Panel::drawSetTexture( int id )
{
	_surfaceBase->drawSetTexture( id );
}

void Panel::drawTexturedRect( int x0, int y0, int x1, int y1 )
{
	_surfaceBase->drawTexturedRect( x0, y0, x1, y1 );
}

void Panel::getAbsExtents( int &x0, int &y0, int &x1, int &y1 )
{
	x0 = _loc[0];
	y0 = _loc[1];
	x1 = x0 + _size[0];
	y1 = y0 + _size[1];
}

void Panel::setParent( Panel *newParent )
{
	if ( _parent )
		_parent->removeChild( this );
	if ( !newParent )
		return;
	_parent = newParent;
	_parent->_childDar.putElement( this );
	setSurfaceBaseTraverse( _parent->_surfaceBase );
}

void Panel::addChild( Panel *child )
{
	if ( child->_parent )
		child->_parent->removeChild( child );
	child->_parent = this;
	_childDar.putElement( child );
	child->setSurfaceBaseTraverse( _surfaceBase );
}

void Panel::insertChildAt( Panel *child, int index )
{
	if ( _childDar.hasElement( child ) )
		return;
	if ( child->_parent )
		child->_parent->removeChild( child );
	child->_parent = this;
	_childDar.insertElementAt( child, index );
	child->setSurfaceBaseTraverse( _surfaceBase );
}

void Panel::removeChild( Panel *child )
{
	child->_parent = null;
	child->_surfaceBase = null;
	_childDar.removeElement( child );
}

void Panel::setSurfaceBaseTraverse( SurfaceBase *surfaceBase )
{
	_surfaceBase = surfaceBase;
	for ( int i = 0; i < _childDar.getCount(); i++ )
		_childDar[i]->setSurfaceBaseTraverse( surfaceBase );
}

bool Panel::wasMousePressed( MouseCode code )
{
	return getApp()->wasMousePressed( code, this );
}

bool Panel::wasMouseDoublePressed( MouseCode code )
{
	return getApp()->wasMouseDoublePressed( code, this );
}

bool Panel::isMouseDown( MouseCode code )
{
	return getApp()->isMouseDown( code, this );
}

bool Panel::wasMouseReleased( MouseCode code )
{
	return getApp()->wasMouseReleased( code, this );
}

bool Panel::wasKeyPressed( KeyCode code )
{
	return getApp()->wasKeyPressed( code, this );
}

bool Panel::isKeyDown( KeyCode code )
{
	return getApp()->isKeyDown( code, this );
}

bool Panel::wasKeyTyped( KeyCode code )
{
	return getApp()->wasKeyTyped( code, this );
}

bool Panel::wasKeyReleased( KeyCode code )
{
	return getApp()->wasKeyReleased( code, this );
}

void Panel::addInputSignal( InputSignal *s )
{
	_inputSignalDar.putElement( s );
}

void Panel::removeInputSignal( InputSignal *s )
{
	_inputSignalDar.removeElement( s );
}

void Panel::addRepaintSignal( RepaintSignal *s )
{
	_repaintSignalDar.putElement( s );
}

void Panel::removeRepaintSignal( RepaintSignal *s )
{
	_repaintSignalDar.removeElement( s );
}

void Panel::internalCursorMoved( int x, int y )
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		_buildGroup->cursorMoved( x, y, this );
		return;
	}
	screenToLocal( x, y );
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->cursorMoved( x, y, this );
}

void Panel::internalCursorEntered()
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->cursorEntered( this );
}

void Panel::internalCursorExited()
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->cursorExited( this );
}

void Panel::internalMousePressed( MouseCode code )
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		_buildGroup->mousePressed( code, this );
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->mousePressed( code, this );
}

void Panel::internalMouseReleased( MouseCode code )
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		_buildGroup->mouseReleased( code, this );
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->mouseReleased( code, this );
}

void Panel::internalMouseDoublePressed( MouseCode code )
{
	if ( isCursorNone() )
		return;
	if ( isBuildGroupEnabled() )
	{
		_buildGroup->mouseDoublePressed( code, this );
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->mouseDoublePressed( code, this );
}

void Panel::internalKeyPressed( KeyCode code )
{
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->keyPressed( code, this );
}

void Panel::internalMouseWheeled( int delta )
{
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->mouseWheeled( delta, this );
}

void Panel::internalKeyTyped( KeyCode code )
{
	if ( isBuildGroupEnabled() )
	{
		_buildGroup->keyTyped( code, this );
		return;
	}
	if ( isAutoFocusNavEnabled() )
	{
		if ( code == KEY_TAB )
		{
			if ( isKeyDown( KEY_LSHIFT ) || isKeyDown( KEY_RSHIFT ) || isKeyDown( KEY_LCONTROL ) )
				requestFocusPrev();
			else
				requestFocusNext();
		}
		else if ( code == KEY_UP )
			requestFocusPrev();
		else if ( code == KEY_DOWN )
			requestFocusNext();
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->keyTyped( code, this );
}

void Panel::internalKeyReleased( KeyCode code )
{
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->keyReleased( code, this );
}

void Panel::internalKeyFocusTicked()
{
	if ( isBuildGroupEnabled() )
	{
		return;
	}
	for ( int i = 0; i < _inputSignalDar.getCount(); i++ )
		_inputSignalDar[i]->keyFocusTicked( this );
}

void Panel::internalSetCursor()
{
	Cursor *cursor = null;
	if ( isBuildGroupEnabled() )
		cursor = _buildGroup->getCursor( this );
	if ( _surfaceBase )
		_surfaceBase->setCursor( getCursor() );
}

bool Panel::isWithin( int x, int y )
{
	screenToLocal( x, y );
	if ( x < 0 )
		return false;
	if ( y < 0 )
		return false;
	if ( x >= _size[0] )
		return false;
	if ( y >= _size[1] )
		return false;
	return true;
}

Panel *Panel::isWithinTraverse( int x, int y )
{
	if ( !_visible )
		return null;
	if ( !isWithin( x, y ) )
		return null;
	for ( int i = _childDar.getCount() - 1; i >= 0; i-- )
	{
		Panel *panel = _childDar[i]->isWithinTraverse( x, y );
		if ( panel )
			return panel;
	}
	return this;
}

void Panel::localToScreen( int &x, int &y )
{
	x += _loc[0];
	y += _loc[1];
}

void Panel::screenToLocal( int &x, int &y )
{
	x -= _loc[0];
	y -= _loc[1];
}

void Panel::setCursor( Cursor *cursor )
{
	_schemeCursor = Scheme::scu_user;
	_cursor = cursor;
}

void Panel::setCursor( Scheme::SchemeCursor scu )
{
	_cursor = null;
	_schemeCursor = scu;
}

Cursor *Panel::getCursor()
{
	if ( getApp()->getCursorOveride() )
		return getApp()->getCursorOveride();
	if ( _schemeCursor != Scheme::scu_user )
		return getApp()->getScheme()->getCursor( _schemeCursor );
	return _cursor;
}

void Panel::setMinimumSize( int wide, int tall )
{
	_minimumSize[0] = wide;
	_minimumSize[1] = tall;
}

void Panel::requestFocus()
{
	getApp()->requestFocus( this );
}

bool Panel::hasFocus()
{
	if ( getApp()->getFocus() == this )
	{
		return true;
	}
	return false;
}

void Panel::getClipRect( int &x0, int &y0, int &x1, int &y1 )
{
	x0 = _clipRect[0];
	y0 = _clipRect[1];
	x1 = _clipRect[2];
	y1 = _clipRect[3];
}

int Panel::getChildCount()
{
	return _childDar.getCount();
}

Panel *Panel::getChild( int index )
{
	return _childDar[index];
}

void Panel::setLayout( Layout *layout )
{
	_layout = layout;
	invalidateLayout( false );
}

void Panel::invalidateLayout( bool layoutNow )
{
	_needsLayout = true;
	if ( layoutNow )
		internalPerformLayout();
}

void Panel::performLayout() {}

void Panel::internalPerformLayout()
{
	_needsLayout = false;
	if ( _layout )
		_layout->performLayout( this );
	else
		performLayout();
	repaint();
}

void Panel::setFocusNavGroup( FocusNavGroup *focusNavGroup )
{
	_focusNavGroup = focusNavGroup;
	if ( _focusNavGroup )
		_focusNavGroup->addPanel( this );
}

void Panel::requestFocusPrev()
{
	if ( _focusNavGroup )
		_focusNavGroup->requestFocusPrev();
}

void Panel::requestFocusNext()
{
	if ( _focusNavGroup )
		_focusNavGroup->requestFocusNext();
}

void Panel::addFocusChangeSignal( FocusChangeSignal *s )
{
	_focusChangeSignalDar.putElement( s );
}

void Panel::internalFocusChanged( bool lost )
{
	if ( !lost && _focusNavGroup )
		_focusNavGroup->setCurrentPanel( this );
	for ( int i = 0; i < _focusChangeSignalDar.getCount(); i++ )
	{
		_focusChangeSignalDar[i]->focusChanged( lost, this );
	}
}

bool Panel::isAutoFocusNavEnabled()
{
	return _autoFocusNavEnabled;
}

void Panel::setAutoFocusNavEnabled( bool state )
{
	_autoFocusNavEnabled = state;
}

void Panel::setBorder( Border *border )
{
	_border = border;
}

void Panel::getMinimumSize( int &wide, int &tall )
{
	wide = _minimumSize[0];
	tall = _minimumSize[1];
}

void Panel::setPaintBorderEnabled( bool state )
{
	_paintBorderEnabled = state;
}

void Panel::setPaintBackgroundEnabled( bool state )
{
	_paintBackgroundEnabled = state;
}

void Panel::setPaintEnabled( bool state )
{
	_paintEnabled = state;
}

void Panel::getInset( int &left, int &top, int &right, int &bottom )
{
	if ( !_border )
	{
		left = 0;
		top = 0;
		right = 0;
		bottom = 0;
	}
	else
		_border->getInset( left, top, right, bottom );
}

void Panel::getPaintSize( int &wide, int &tall )
{
	if ( !_border )
	{
		wide = _size[0];
		tall = _size[1];
		return;
	}
	int left, top, right, bottom;
	_border->getInset( left, top, right, bottom );
	wide = _size[0] - ( left + right );
	tall = _size[1] - ( top + bottom );
}

void Panel::setPreferredSize( int wide, int tall )
{
	_preferredSize[0] = wide;
	_preferredSize[1] = tall;
}

void Panel::getPreferredSize( int &wide, int &tall )
{
	wide = _preferredSize[0];
	tall = _preferredSize[1];
}

SurfaceBase *Panel::getSurfaceBase()
{
	return _surfaceBase;
}

int Panel::getWide()
{
	return _size[0];
}

int Panel::getTall()
{
	return _size[1];
}

bool Panel::isEnabled()
{
	return _enabled;
}

void Panel::setEnabled( bool state )
{
	_enabled = state;
}

void Panel::setBuildGroup( BuildGroup *buildGroup, const char *panelPersistanceName )
{
	_buildGroup = buildGroup;
	_buildGroup->panelAdded( this, panelPersistanceName );
}

bool Panel::isBuildGroupEnabled()
{
	if ( !_buildGroup )
		return false;
	return _buildGroup->isEnabled();
}

void Panel::removeAllChildren()
{
	_childDar.removeAll();
}

void Panel::repaintParent()
{
	if ( _parent )
		_parent->repaint();
}

Panel *Panel::createPropertyPanel()
{
	TreeFolder *root = new TreeFolder( "Properties" );
	TreeFolder *folder = new TreeFolder( "Panel" );
	folder->addChild( new Label( "setPos" ) );
	folder->addChild( new Label( "setSize" ) );
	folder->addChild( new Label( "setBorder" ) );
	folder->addChild( new Label( "setLayout" ) );
	root->addChild( folder );
	return root;
}

void Panel::getPersistanceText( char *buf, int bufLen )
{
	int version = 0;
	int x, y, wide, tall;
	getBounds( x, y, wide, tall );
	sprintf( buf, "->setBounds(%d,%d,%d,%d);\n", x, y, wide, tall );
}

void Panel::applyPersistanceText( const char *buf ) {}

void Panel::setFgColor( Scheme::SchemeColor sc )
{
	_fgColor.setColor( sc );
}

void Panel::setBgColor( Scheme::SchemeColor sc )
{
	_bgColor.setColor( sc );
}

void Panel::setFgColor( int r, int g, int b, int a )
{
	_fgColor.setColor( r, g, b, a );
}

void Panel::setBgColor( int r, int g, int b, int a )
{
	_bgColor.setColor( r, g, b, a );
}

void Panel::getFgColor( int &r, int &g, int &b, int &a )
{
	_fgColor.getColor( r, g, b, a );
}

void Panel::getBgColor( int &r, int &g, int &b, int &a )
{
	_bgColor.getColor( r, g, b, a );
}

// Scout otherwise creates an extra, discarded mouse-capture specialization
// that renumbers both recursive traversal routines. Inferred for GCC 5 i386.
#if defined( __i386__ ) && defined( __GNUC__ ) && __GNUC__ == 5 && !defined( __clang__ )
HLSDK_GCC_OPTIMIZE("no-ipa-cp")
#endif
void Panel::setAsMouseCapture( bool state )
{
	if ( !state )
		getApp()->setMouseCapture( null );
	else
		getApp()->setMouseCapture( this );
}

void Panel::setAsMouseArena( bool state )
{
	getApp()->setMouseArena( this );
}

App *Panel::getApp()
{
	return App::getInstance();
}

void Panel::setBgColor( Color color )
{
	_bgColor = color;
}

void Panel::setFgColor( Color color )
{
	_fgColor = color;
}

void Panel::getBgColor( Color &color )
{
	color = _bgColor;
}

void Panel::getFgColor( Color &color )
{
	color = _fgColor;
}

void Panel::getVirtualSize( int &wide, int &tall )
{
	getSize( wide, tall );
}

void Panel::setLayoutInfo( LayoutInfo *layoutInfo )
{
	_layoutInfo = layoutInfo;
}

LayoutInfo *Panel::getLayoutInfo()
{
	return _layoutInfo;
}

bool Panel::isCursorNone()
{
	Cursor *cursor = getCursor();
	if ( !cursor )
		return true;
	if ( cursor->getDefaultCursor() == Cursor::dc_none )
		return true;
	return false;
}
