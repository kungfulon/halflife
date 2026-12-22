#include <VGUI_BorderLayout.h>
#include <VGUI_Panel.h>
#include <VGUI_LayoutInfo.h>

using namespace vgui;

namespace vgui
{
class BorderLayoutInfo : public LayoutInfo
{
public:
	BorderLayout::Alignment _alignment;
	BorderLayoutInfo( BorderLayout::Alignment alignment )
	{
		_alignment = alignment;
	}
	virtual LayoutInfo *getThis()
	{
		return this;
	}
};
} // namespace vgui

BorderLayout::BorderLayout( int inset )
{
	_inset = inset;
}

LayoutInfo *BorderLayout::createLayoutInfo( BorderLayout::Alignment alignment )
{
	return new BorderLayoutInfo( alignment );
}

void BorderLayout::performLayout( Panel *panel )
{
	int wide, tall;
	panel->getSize( wide, tall );
	int maxNorth = 0, maxSouth = 0, maxEast = 0, maxWest = 0;
	int i;
	for ( i = 0; i < panel->getChildCount(); i++ )
	{
		BorderLayoutInfo *info = dynamic_cast<BorderLayoutInfo *>( panel->getChild( i )->getLayoutInfo() );
		if ( info )
		{
			Panel *child = panel->getChild( i );
			switch ( info->_alignment )
			{
			case a_north:
				if ( child->getTall() > maxNorth )
					maxNorth = child->getTall();
				break;
			case a_south:
				if ( child->getTall() > maxSouth )
					maxSouth = child->getTall();
				break;
			case a_west:
				if ( child->getWide() > maxWest )
					maxWest = child->getWide();
				break;
			case a_east:
				// The original compares height here, then records the width.
				if ( child->getTall() > maxEast )
					maxEast = child->getWide();
				break;
			}
		}
	}
	int x0 = maxWest, y0 = maxNorth, x1 = wide - maxEast, y1 = tall - maxSouth;
	x0 += _inset;
	y0 += _inset;
	x1 -= _inset;
	y1 -= _inset;
	for ( i = 0; i < panel->getChildCount(); i++ )
	{
		BorderLayoutInfo *info = dynamic_cast<BorderLayoutInfo *>( panel->getChild( i )->getLayoutInfo() );
		Alignment alignment;
		if ( info )
			alignment = info->_alignment;
		else
			continue;
		Panel *child = panel->getChild( i );
		switch ( alignment )
		{
		case a_north:
			child->setBounds( 0, 0, wide, y0 );
			break;
		case a_south:
			child->setBounds( 0, y1, wide, tall - y1 );
			break;
		case a_west:
			child->setBounds( 0, y0, x0, y1 - y0 );
			break;
		case a_east:
			child->setBounds( x1, y0, wide - x1, y1 - y0 );
			break;
		case a_center:
			child->setBounds( x0, y0, x1 - x0, y1 - y0 );
			break;
		}
	}
}
