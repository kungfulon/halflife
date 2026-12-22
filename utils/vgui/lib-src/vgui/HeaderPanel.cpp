#include <VGUI_HeaderPanel.h>
#include <VGUI_App.h>
#include <VGUI_InputSignal.h>
#include <VGUI_MouseCode.h>
#include <VGUI_KeyCode.h>
#include <VGUI_ChangeSignal.h>

using namespace vgui;

namespace
{
class HeaderPanelSignal : public InputSignal
{
public:
	HeaderPanelSignal( HeaderPanel *headerPanel )
	{
		_headerPanel = headerPanel;
	}
	virtual void cursorMoved( int x, int y, Panel *panel )
	{
		_headerPanel->privateCursorMoved( x, y, panel );
	}
	virtual void cursorEntered( Panel * ) {}
	virtual void cursorExited( Panel * ) {}
	virtual void mouseDoublePressed( MouseCode, Panel * ) {}
	virtual void mousePressed( MouseCode code, Panel *panel )
	{
		_headerPanel->privateMousePressed( code, panel );
	}
	virtual void mouseReleased( MouseCode code, Panel *panel )
	{
		_headerPanel->privateMouseReleased( code, panel );
	}
	virtual void mouseWheeled( int delta, Panel *panel ) {}
	virtual void keyPressed( KeyCode, Panel * ) {}
	virtual void keyTyped( KeyCode, Panel * ) {}
	virtual void keyReleased( KeyCode code, Panel *panel ) {}
	virtual void keyFocusTicked( Panel *panel ) {}

protected:
	HeaderPanel *_headerPanel;
};
} // namespace

HeaderPanel::HeaderPanel( int x, int y, int wide, int tall ) : Panel( x, y, wide, tall )
{
	_sliderWide = 11;
	_dragging = false;
	_sectionLayer = new Panel( 0, 0, wide, tall );
	_sectionLayer->setPaintBorderEnabled( false );
	_sectionLayer->setPaintBackgroundEnabled( false );
	_sectionLayer->setPaintEnabled( false );
	_sectionLayer->setParent( this );
}

void HeaderPanel::addSectionPanel( Panel *panel )
{
	invalidateLayout( true );
	int x = 0;
	// The first section passes indeterminate y, wide and tall to setBounds in the original.
	int y, wide, tall;
	for ( int i = 0; i < _sectionPanelDar.getCount(); i++ )
	{
		_sectionPanelDar[i]->getBounds( x, y, wide, tall );
		x += wide + _sliderWide;
	}
	_sectionPanelDar.addElement( panel );
	panel->setPos( x, 0 );
	panel->setParent( _sectionLayer );
	panel->setBounds( x, y, wide, tall );
	getPaintSize( wide, tall );
	Panel *slider = new Panel( 0, 0, _sliderWide, tall );
	slider->setPaintBorderEnabled( false );
	slider->setPaintBackgroundEnabled( false );
	slider->setPaintEnabled( false );
	slider->setPos( x + wide, 0 );
	slider->addInputSignal( new HeaderPanelSignal( this ) );
	slider->setCursor( getApp()->getScheme()->getCursor( Scheme::scu_sizewe ) );
	slider->setParent( this );
	_sliderPanelDar.addElement( slider );
	invalidateLayout( false );
	fireChangeSignal();
	repaint();
}

void HeaderPanel::setSliderPos( int sliderIndex, int pos )
{
	_sliderPanelDar[sliderIndex]->setPos( pos - _sliderWide / 2, 0 );
	invalidateLayout( false );
	fireChangeSignal();
	repaint();
}

int HeaderPanel::getSectionCount()
{
	return _sectionPanelDar.getCount();
}

void HeaderPanel::getSectionExtents( int sectionIndex, int &x0, int &x1 )
{
	int x, y, wide, tall;
	_sectionPanelDar[sectionIndex]->getBounds( x, y, wide, tall );
	x0 = x;
	x1 = x + wide;
}

void HeaderPanel::addChangeSignal( ChangeSignal *s )
{
	_changeSignalDar.putElement( s );
}

void HeaderPanel::fireChangeSignal()
{
	invalidateLayout( true );
	for ( int i = 0; i < _changeSignalDar.getCount(); i++ )
		_changeSignalDar[i]->valueChanged( this );
}

void HeaderPanel::performLayout()
{
	int x0 = 0;
	int x1;
	int x, y, wide, tall;
	getPaintSize( wide, tall );
	_sectionLayer->setBounds( 0, 0, wide, tall );
	for ( int i = 0; i < _sectionPanelDar.getCount(); i++ )
	{
		Panel *slider = _sliderPanelDar[i];
		slider->getPos( x, y );
		x1 = x + _sliderWide / 2;
		Panel *panel = _sectionPanelDar[i];
		panel->setBounds( x0, 0, x1 - x0, tall );
		x0 = x1;
	}
}

void HeaderPanel::privateCursorMoved( int x, int y, Panel *panel )
{
	if ( !_dragging )
		return;
	getApp()->getCursorPos( x, y );
	screenToLocal( x, y );
	setSliderPos( _dragSliderIndex, x - _dragSliderStartX + _dragSliderStartPos );
	invalidateLayout( false );
	repaint();
}

void HeaderPanel::privateMousePressed( MouseCode code, Panel *panel )
{
	int mx, my;
	getApp()->getCursorPos( mx, my );
	screenToLocal( mx, my );
	for ( int i = 0; i < _sliderPanelDar.getCount(); i++ )
	{
		Panel *slider = _sliderPanelDar[i];
		if ( slider == panel )
		{
			int x, y;
			slider->getPos( x, y );
			_dragging = true;
			_dragSliderIndex = i;
			_dragSliderStartPos = x + _sliderWide / 2;
			_dragSliderStartX = mx;
			slider->setAsMouseCapture( true );
			break;
		}
	}
}

void HeaderPanel::privateMouseReleased( MouseCode code, Panel *panel )
{
	_dragging = false;
	panel->setAsMouseCapture( false );
}
