#include <VGUI_MenuSeparator.h>

using namespace vgui;

MenuSeparator::MenuSeparator( const char *text ) : Label( text )
{
	setFont( Scheme::sf_primary3 );
}

void MenuSeparator::paintBackground()
{
	int wide, tall;
	getPaintSize( wide, tall );
	drawSetColor( Scheme::sc_secondary3 );
	drawFilledRect( 0, 0, wide, tall );
	int textWide, textTall;
	int gap = 2;
	int tgap = 2;
	getTextSize( textWide, textTall );
	if ( textWide > 0 )
		textWide += 2 * tgap;
	int wide2 = wide / 2;
	int tall2 = textTall / 2 - 1;
	int x0 = wide2 - textWide / 2;
	int x1 = wide2 + textWide / 2;
	drawSetColor( Scheme::sc_secondary1 );
	drawFilledRect( gap, tall2, x0, tall2 + 1 );
	drawFilledRect( x1, tall2, wide - gap, tall2 + 1 );
	drawSetColor( Scheme::sc_white );
	drawFilledRect( gap, tall2 + 1, x0, tall2 + 2 );
	drawFilledRect( x1, tall2 + 1, wide - gap, tall2 + 2 );
}
