// The label only needs an IImage pointer here. Delay the full class until
// after CMissionRadioButton so Scout emits their RTTI in the original order.
#define VGUI_IIMAGE_H
namespace vgui2 { class IImage; }
#include "missionradiobutton.h"
#undef VGUI_IIMAGE_H
#include "vgui/IImage.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui_controls/TextImage.h"

using namespace vgui2;

CMissionRadioButton::CMissionRadioButton( Panel *parent, const char *panelName, const char *text ) :
	RadioButton( parent, panelName, text )
{
	m_iMarlettTall = 0;
}

CMissionRadioButton::~CMissionRadioButton()
{
}

void CMissionRadioButton::ApplySchemeSettings( IScheme *pScheme )
{
	RadioButton::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "Mission/ButtonTextColor", pScheme ) );
	SetDisabledFgColor1( GetSchemeColor( "Mission/ButtonDisabledFgColor1", pScheme ) );
	SetDisabledFgColor2( GetSchemeColor( "Mission/ButtonDisabledFgColor2", pScheme ) );
	SetDefaultColor( GetSchemeColor( "Mission/ButtonDefaultFgColor", pScheme ), GetSchemeColor( "Mission/ButtonDefaultBgColor", pScheme ) );
	SetArmedColor( GetSchemeColor( "Mission/ButtonArmedFgColor", pScheme ), GetSchemeColor( "Mission/ButtonArmedBgColor", pScheme ) );
	SetDepressedColor( GetSchemeColor( "Mission/ButtonDepressedFgColor", pScheme ), GetSchemeColor( "Mission/ButtonDepressedBgColor", pScheme ) );
	SetKeyFocusBorder( pScheme->GetBorder( "WorldMapMissionButtonKeyFocusBorder" ) );
	m_iMarlettTall = surface()->GetFontTall( pScheme->GetFont( "Marlett", true ) );
}

void CMissionRadioButton::Paint()
{
	IImage *missionImage = GetImageAtIndex( 0 );
	TextImage *missionText = dynamic_cast<TextImage *>( GetImageAtIndex( 1 ) );

	wchar_t text[2];
	missionText->GetText( text, 2 );

	int textHeight = surface()->GetFontTall( missionText->GetFont() );
	int textAscent = surface()->GetFontAscent( missionText->GetFont(), text[0] );
	int textDescent = textHeight - textAscent;
	int textWidth;
	missionText->GetDrawWidth( textWidth );

	int imageHeight, imageWide;
	missionImage->GetSize( imageWide, imageHeight );
	imageHeight = m_iMarlettTall;

	int labelHeight, labelWide;
	GetSize( labelWide, labelHeight );

	int ImageToTextOffset = scheme()->GetProportionalScaledValue( 8 );
	missionImage->SetPos( 0, labelHeight - imageHeight );
	missionImage->Paint();

	int textX = imageWide + ImageToTextOffset;
	int textY = labelHeight - textHeight - ( imageHeight - textHeight ) / 2;
	missionText->SetPos( textX, textY );
	if ( IsEnabled() )
	{
		missionText->SetColor( GetFgColor() );
	}
	else
	{
		missionText->SetPos( textX + 1, textY + 1 );
		missionText->SetColor( GetDisabledFgColor1() );
		missionText->Paint();
		surface()->DrawFlushText();
		missionText->SetPos( textX, textY );
		missionText->SetColor( GetDisabledFgColor2() );
	}

	missionText->Paint();
}
