#include <VGUI_TreeFolder.h>
#include <VGUI_Label.h>
#include <VGUI_Layout.h>
#include <VGUI_InputSignal.h>
#include <VGUI_KeyCode.h>
#include <VGUI_MouseCode.h>

using namespace vgui;

namespace
{
class FooTabFolderVerticalLayout : public Layout
{
public:
	FooTabFolderVerticalLayout( int hgap, int vgap )
	{
		_hgap = hgap;
		_vgap = vgap;
	}
	virtual void performLayout( Panel *panel )
	{
		TreeFolder *folder;
		int maxx = 0;
		int wide, tall, xx, yy = 0;
		for ( int i = 0; i < panel->getChildCount(); i++ )
		{
			Panel *child = panel->getChild( i );
			folder = dynamic_cast<TreeFolder *>( child );
			if ( folder != null )
				folder->invalidateLayout( true );
			child->getSize( wide, tall );
			if ( i == 0 )
				xx = 0;
			else
				xx = _hgap;
			child->setPos( xx, yy );
			if ( xx + wide > maxx )
				maxx = xx + wide;
			yy += tall + _vgap;
		}
		folder = dynamic_cast<TreeFolder *>( panel );
		if ( folder != null )
		{
			if ( folder->isOpened() )
				panel->setSize( maxx + 2, yy );
			else
			{
				Panel *child = panel->getChild( 0 );
				if ( child != null )
				{
					child->getSize( wide, tall );
					folder->setSize( wide, tall );
				}
			}
		}
	}

protected:
	int _hgap;
	int _vgap;
};
} // namespace
namespace
{
class FooTreeFolderDefaultHandler : public InputSignal
{
public:
	FooTreeFolderDefaultHandler( TreeFolder *treeFolder )
	{
		_treeFolder = treeFolder;
	}
	virtual void cursorMoved( int x, int y, Panel *panel ) {}
	virtual void cursorEntered( Panel * ) {}
	virtual void cursorExited( Panel * ) {}
	virtual void mousePressed( MouseCode code, Panel *panel )
	{
		_treeFolder->setOpened( !_treeFolder->isOpened() );
	}
	virtual void mouseDoublePressed( MouseCode, Panel * ) {}
	virtual void mouseReleased( MouseCode, Panel * ) {}
	virtual void mouseWheeled( int delta, Panel *panel ) {}
	virtual void keyPressed( KeyCode, Panel * ) {}
	virtual void keyTyped( KeyCode, Panel * ) {}
	virtual void keyReleased( KeyCode code, Panel *panel ) {}
	virtual void keyFocusTicked( Panel *panel ) {}

protected:
	TreeFolder *_treeFolder;
};
} // namespace

void TreeFolder::init( const char *name )
{
	_opened = false;
	Label *label = new Label( name, 0, 0 );
	label->addInputSignal( new FooTreeFolderDefaultHandler( this ) );
	label->setParent( this );
	setLayout( new FooTabFolderVerticalLayout( 30, 3 ) );
}

TreeFolder::TreeFolder( const char *name ) : Panel( 0, 0, 500, 500 )
{
	init( name );
}

TreeFolder::TreeFolder( const char *name, int x, int y ) : Panel( x, y, 500, 500 )
{
	init( name );
}

void TreeFolder::setOpened( bool state )
{
	if ( _opened == state )
		return;
	_opened = state;
	TreeFolder *top = null;
	for ( Panel *trav = this; trav != null; trav = trav->getParent() )
	{
		TreeFolder *folder = dynamic_cast<TreeFolder *>( trav );
		if ( folder != null )
		{
			folder->invalidateLayout( true );
			top = folder;
		}
	}
	if ( top != null )
		top->repaintParent();
}

bool TreeFolder::isOpened()
{
	return _opened;
}

void TreeFolder::paintBackground()
{
	int x0 = 15;
	int x1 = 30;
	int y0 = 10;
	int y1 = y0;
	drawSetColor( Scheme::sc_black );
	int i;
	for ( i = 1; i < getChildCount(); i++ )
	{
		Panel *child = getChild( i );
		int x, y, wide, tall;
		child->getBounds( x, y, wide, tall );
		if ( dynamic_cast<TreeFolder *>( child ) != null )
			y += 10;
		else
			y += tall / 2;
		drawFilledRect( x0, y, x1, y + 1 );
		y1 = y;
	}
	drawFilledRect( x0, y0, x0 + 1, y1 );
	for ( i = 1; i < getChildCount(); i++ )
	{
		Panel *child = getChild( i );
		int x, y, wide, tall;
		child->getBounds( x, y, wide, tall );
		TreeFolder *folder = dynamic_cast<TreeFolder *>( child );
		if ( folder != null )
		{
			y += 10;
			drawSetColor( Scheme::sc_white );
			drawFilledRect( x0 - 5, y - 5, x0 + 6, y + 6 );
			drawSetColor( Scheme::sc_black );
			drawOutlinedRect( x0 - 5, y - 5, x0 + 6, y + 6 );
			drawFilledRect( x0 - 3, y, x0 + 4, y + 1 );
			if ( !folder->isOpened() )
				drawFilledRect( x0, y - 3, x0 + 1, y + 4 );
		}
	}
}

void TreeFolder::setOpenedTraverse( bool state )
{
	// The original opens this node unconditionally before forwarding state.
	setOpened( true );
	for ( int i = 0; i < getChildCount(); i++ )
	{
		TreeFolder *folder = dynamic_cast<TreeFolder *>( getChild( i ) );
		if ( folder != null )
			folder->setOpenedTraverse( state );
	}
}
