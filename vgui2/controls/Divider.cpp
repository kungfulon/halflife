#include "vgui_controls/Divider.h"
#include "vgui/IScheme.h"

using namespace vgui2;

Divider::Divider( Panel *parent, const char *name )
	: Panel( parent, name )
{
	SetSize( 128, 2 );
}

Divider::~Divider()
{
}

void Divider::ApplySchemeSettings( IScheme *pScheme )
{
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
	Panel::ApplySchemeSettings( pScheme );
}
