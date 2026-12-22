#include <ctype.h>
#include "vgui_controls/Label.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/Controls.h"
#include "vgui/IPanel.h"
#include "vgui/IInput.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <wctype.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <algorithm>

using namespace vgui2;

Label::Label( Panel *parent, const char *panelName, const char *text )
	: Panel( parent, panelName )
{
	Init();
	_textImage = new TextImage( text );
	_textImage->SetColor( Color( 0, 0, 0, 0 ) );
	SetText( text );
	_textImageIndex = AddImage( _textImage, 0 );
}

Label::Label( Panel *parent, const char *panelName, const wchar_t *wszText )
	: Panel( parent, panelName )
{
	Init();
	_textImage = new TextImage( wszText );
	_textImage->SetColor( Color( 0, 0, 0, 0 ) );
	SetText( wszText );
	_textImageIndex = AddImage( _textImage, 0 );
}

Label::~Label()
{
	delete _textImage;
	if ( _associateName )
	{
		delete [] _associateName;
	}
	_associateName = NULL;
	if ( _fontOverrideName )
	{
		delete [] _fontOverrideName;
		_fontOverrideName = NULL;
	}
}

void Label::Init()
{
	_contentAlignment = a_west;
	_textColorState = CS_NORMAL;
	_textInset[0] = 0;
	_textInset[1] = 0;
	_hotkey = 0;
	_associate = NULL;
	_associateName = NULL;
	_fontOverrideName = NULL;
	m_bWrap = false;
	m_bProportionalScaleImages = true;
}

void Label::SetTextColorState( EColorState state )
{
	if ( _textColorState != state )
	{
		_textColorState = state;
		InvalidateLayout( false, false );
	}
}

void Label::GetContentSize( int &wide, int &tall )
{
	if ( !GetFont() )
	{
		IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
		if ( pScheme )
		{
			SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
		}
	}
	int tx0, ty0, tx1, ty1;
	ComputeAlignment( tx0, ty0, tx1, ty1 );
	wide = tx1 - tx0 + _textInset[0];
	int iWide, iTall;
	_textImage->GetSize( iWide, iTall );
	wide -= iWide;
	_textImage->GetContentSize( iWide, iTall );
	wide += iWide;
	for ( int i = 0; i < _imageDar.Count(); i++ )
	{
		wide += _imageDar[i].offset;
	}
	tall = ty1 - ty0 + _textInset[1];
}

wchar_t Label::CalculateHotkey( const char *text )
{
	for ( const char *ch = text; *ch; ch++ )
	{
		if ( *ch == '&' )
		{
			// Two ampersands represent a literal ampersand.
			ch++;

			if ( *ch != '&' )
			{
				if ( !*ch )
				{
					return 0;
				}

				if ( isalnum( *ch ) )
				{
					return tolower( *ch );
				}
			}
		}
	}

	return 0;
}

wchar_t Label::CalculateHotkey( const wchar_t *text )
{
	if ( text )
	{
		for ( const wchar_t *ch = text; *ch; ch++ )
		{
			if ( *ch == L'&' )
			{
				// Two ampersands represent a literal ampersand.
				ch++;

				if ( *ch != L'&' )
				{
					if ( !*ch )
					{
						return 0;
					}

					if ( iswalnum( *ch ) )
					{
						return towlower( *ch );
					}
				}
			}
		}
	}

	return 0;
}

Panel *Label::HasHotkey( wchar_t key )
{
	if ( _hotkey == key )
		return this;
	return NULL;
}

void Label::SetHotkey( wchar_t ch )
{
	_hotkey = towlower( ch );
}

void Label::OnHotkeyPressed()
{
	if ( _associate && !IsBuildModeActive() )
	{
		_associate->RequestFocus( 0 );
	}
}

void Label::OnMousePressed( MouseCode code )
{
	if ( _associate && !IsBuildModeActive() )
	{
		_associate->RequestFocus( 0 );
	}
}

void Label::GetText( char *textOut, int bufferLen )
{
	_textImage->GetText( textOut, bufferLen );
}

void Label::GetText( wchar_t *textOut, int bufferLen )
{
	_textImage->GetText( textOut, bufferLen );
}

void Label::SetText( const char *text )
{
	if ( !text )
	{
		text = "";
	}
	_textImage->SetText( text );
	if ( text[0] == '#' )
	{
		SetHotkey( CalculateHotkey( localize()->Find( text ) ) );
	}
	else
	{
		SetHotkey( CalculateHotkey( text ) );
	}
	InvalidateLayout( false, false );
	Repaint();
}

void Label::SetText( const wchar_t *unicodeString )
{
	_textImage->SetText( unicodeString );
	SetHotkey( CalculateHotkey( unicodeString ) );
	InvalidateLayout( false, false );
	Repaint();
}

void Label::OnDialogVariablesChanged( KeyValues *dialogVariables )
{
	StringIndex_t index = _textImage->GetUnlocalizedTextSymbol();
	if ( index != (StringIndex_t)-1 )
	{
		wchar_t buf[1024];
		localize()->ConstructString( buf, sizeof( buf ), index, dialogVariables );
		SetText( buf );
	}
}

void Label::SetTextInset( int xInset, int yInset )
{
	_textInset[0] = xInset;
	_textInset[1] = yInset;
	int wide, tall;
	GetSize( wide, tall );
	_textImage->SetDrawWidth( wide - _textInset[0] );
}

void Label::SetEnabled( bool state )
{
	Panel::SetEnabled( state );
}

void Label::ComputeAlignment( int &tx0, int &ty0, int &tx1, int &ty1 )
{
	int wide, tall;
	GetPaintSize( wide, tall );
	int tWide, tTall;
	tx0 = 0;
	ty0 = 0;
	int maxX = 0, maxY = 0;
	int actualXAlignment = _contentAlignment;
	for ( int i = 0; i < _imageDar.Count(); i++ )
	{
		TImageInfo &imageInfo = _imageDar[i];
		IImage *image = imageInfo.image;
		if ( !image )
			continue;

		int iWide, iTall;
		image->GetSize( iWide, iTall );
		if ( m_bProportionalScaleImages && image != _textImage )
		{
			iWide = GetProportionalScaledValue( iWide );
			iTall = GetProportionalScaledValue( iTall );
		}
		if ( iWide > wide )
		{
			actualXAlignment = a_west;
		}
		maxY = std::max( maxY, iTall );
		maxX = maxX + iWide + imageInfo.offset;
	}
	switch ( actualXAlignment )
	{
	case a_northwest: case a_west: case a_southwest:
		tx0 = 0;
		break;
	case a_north: case a_center: case a_south:
		tWide = wide - maxX;
		tx0 = tWide / 2;
		break;
	case a_northeast: case a_east: case a_southeast:
		tWide = wide - maxX;
		tx0 = tWide;
		break;
	default:
		break;
	}
	switch ( _contentAlignment )
	{
	case a_northwest: case a_north: case a_northeast:
		ty0 = 0;
		break;
	case a_west: case a_center: case a_east:
		tTall = tall - maxY;
		ty0 = tTall / 2;
		break;
	case a_southwest: case a_south: case a_southeast:
		tTall = tall - maxY;
		ty0 = tTall;
		break;
	default:
		break;
	}
	tx1 = tx0 + maxX;
	ty1 = ty0 + maxY;
}

void Label::Paint()
{
	int tx0, ty0, tx1, ty1;
	ComputeAlignment( tx0, ty0, tx1, ty1 );
	if ( _associateName )
	{
		SetAssociatedControl( FindSiblingByName( _associateName ) );
		if ( _associateName )
		{
			delete [] _associateName;
		}
		_associateName = NULL;
	}
	int labelWide, labelTall;
	GetSize( labelWide, labelTall );
	int x = tx0, y = ty0 + _textInset[1];
	int imageYPos = y;
	for ( int i = 0; i < _imageDar.Count(); i++ )
	{
		TImageInfo &imageInfo = _imageDar[i];
		IImage *image = imageInfo.image;
		if ( !image )
		{
			continue;
		}
		int originalWide, originalTall;
		image->GetSize( originalWide, originalTall );
		int wide, tall;
		if ( image == _textImage || !m_bProportionalScaleImages )
		{
			wide = originalWide;
			tall = originalTall;
		}
		else
		{
			wide = GetProportionalScaledValue( originalWide );
			tall = GetProportionalScaledValue( originalTall );
			image->SetSize( wide, tall );
		}
		x += imageInfo.offset;
		if ( (const unsigned int &)_textImageIndex == (unsigned int)i )
		{
			x += _textInset[0];
		}
		if ( imageInfo.xpos >= 0 )
		{
			x = imageInfo.xpos;
		}
		y = imageYPos;
		image->SetPos( x, imageYPos );
		if ( _contentAlignment >= a_west && _contentAlignment <= a_east )
		{
			int iw = tx1 - tx0, it = ty1 - ty0;
			if ( tall < it )
			{
				y += (it - tall) >> 1;
				image->SetPos( x, y );
			}
		}
		if ( imageInfo.width >= 0 && wide > imageInfo.width )
		{
			image->SetSize( imageInfo.width, tall );
		}
		if ( image == _textImage )
		{
			if ( IsEnabled() )
			{
				if ( _associate && ipanel()->HasParent( input()->GetFocus(), _associate->GetVPanel() ) )
				{
					_textImage->SetColor( _associateColor );
				}
				else
				{
					_textImage->SetColor( GetFgColor() );
				}
			}
			else
			{
				_textImage->SetPos( x + GetProportionalScaledValue( 1 ), y + GetProportionalScaledValue( 1 ) );
				_textImage->SetColor( _disabledFgColor1 );
				_textImage->Paint();
				surface()->DrawFlushText();
				_textImage->SetPos( x, y );
				_textImage->SetColor( _disabledFgColor2 );
			}
			_textImage->Paint();
		}
		else
		{
			image->Paint();
		}
		x += wide;
		image->SetSize( originalWide, originalTall );
	}
}

void Label::DrawDashedLine( int x0, int y0, int x1, int y1, int dashLen, int gapLen )
{
	if ( x1 - x0 > y1 - y0 )
	{
		do
		{
			if ( x0 + dashLen > x1 )
			{
				surface()->DrawFilledRect( x0, y0, x1, y1 );
			}
			else
			{
				surface()->DrawFilledRect( x0, y0, x0 + dashLen, y1 );
			}
			x0 += dashLen;
			x0 += gapLen;
		} while ( x0 <= x1 );
	}
	else
	{
		do
		{
			if ( y0 + dashLen > y1 )
			{
				surface()->DrawFilledRect( x0, y0, x1, y1 );
			}
			else
			{
				surface()->DrawFilledRect( x0, y0, x1, y0 + dashLen );
			}
			y0 += dashLen;
			y0 += gapLen;
		} while ( y0 <= y1 );
	}
}

void Label::SetContentAlignment( Alignment alignment )
{
	_contentAlignment = alignment;
	Repaint();
}

void Label::SizeToContents()
{
	int wide, tall;
	GetContentSize( wide, tall );
	SetSize( wide, tall );
}

void Label::SetFont( HFont font )
{
	_textImage->SetFont( font );
	Repaint();
}

void Label::OnSizeChanged( int wide, int tall )
{
	InvalidateLayout( false, false );
	Panel::OnSizeChanged( wide, tall );
}

HFont Label::GetFont()
{
	return _textImage->GetFont();
}

void Label::SetFgColor( Color color )
{
	if ( GetFgColor() == color )
		return;

	Panel::SetFgColor( color );
	_textImage->SetColor( color );
	Repaint();
}

Color Label::GetFgColor()
{
	Color clr = Panel::GetFgColor();
	return clr;
}

void Label::SetDisabledFgColor1( Color color )
{
	_disabledFgColor1 = color;
}

void Label::SetDisabledFgColor2( Color color )
{
	_disabledFgColor2 = color;
}

Color Label::GetDisabledFgColor1()
{
	return _disabledFgColor1;
}

Color Label::GetDisabledFgColor2()
{
	return _disabledFgColor2;
}

TextImage *Label::GetTextImage()
{
	return _textImage;
}

bool Label::RequestInfo( KeyValues *outputData )
{
	if ( !strcasecmp( outputData->GetName(), "GetText" ) )
	{
		wchar_t wbuf[256];
		_textImage->GetText( wbuf, 255 );
		outputData->SetWString( "text", wbuf );
		return true;
	}
	return Panel::RequestInfo( outputData );
}

void Label::OnSetText( KeyValues *params )
{
	KeyValues *pkvText = params->FindKey( "text", false );
	if ( pkvText )
	{
		if ( pkvText->GetDataType( NULL ) == KeyValues::TYPE_STRING )
		{
			SetText( pkvText->GetString( NULL, "" ) );
		}
		else if ( pkvText->GetDataType( NULL ) == KeyValues::TYPE_WSTRING )
		{
			SetText( pkvText->GetWString( NULL, L"" ) );
		}
	}
}

int Label::AddImage( IImage *image, int offset )
{
	int newImage = _imageDar.AddToTail();
	_imageDar[newImage].image = image;
	_imageDar[newImage].offset = offset;
	_imageDar[newImage].xpos = -1;
	_imageDar[newImage].width = -1;
	InvalidateLayout( false, false );
	return newImage;
}

void Label::ClearImages()
{
	_imageDar.RemoveAll();
	_textImageIndex = -1;
}

void Label::SetImageAtIndex( int index, IImage *image, int offset )
{
	EnsureImageCapacity( index );
	if ( _imageDar[index].image != image || _imageDar[index].offset != offset )
	{
		_imageDar[index].image = image;
		_imageDar[index].offset = offset;
		InvalidateLayout( false, false );
	}
}

IImage *Label::GetImageAtIndex( int index )
{
	return _imageDar[index].image;
}

int Label::GetImageCount()
{
	return _imageDar.Size();
}

int Label::SetTextImageIndex( int newIndex )
{
	if ( newIndex == _textImageIndex )
	{
		return _textImageIndex;
	}
	EnsureImageCapacity( newIndex );
	int oldIndex = _textImageIndex;
	_imageDar[oldIndex].image = NULL;
	if ( newIndex >= 0 )
	{
		_imageDar[newIndex].image = _textImage;
	}
	_textImageIndex = newIndex;
	return oldIndex;
}

void Label::EnsureImageCapacity( int maxIndex )
{
	while ( _imageDar.Count() <= maxIndex )
	{
		AddImage( NULL, 0 );
	}
}

void Label::SetImagePreOffset( int index, int preOffset )
{
	if ( _imageDar.IsValidIndex( index ) && _imageDar[index].offset != preOffset )
	{
		_imageDar[index].offset = preOffset;
		InvalidateLayout( false, false );
	}
}

void Label::SetImageBounds( int index, int x, int width )
{
	_imageDar[index].xpos = x;
	_imageDar[index].width = width;
}

void Label::SetProportionalScaleImages( bool bScale )
{
	m_bProportionalScaleImages = bScale;
}

void Label::SetAssociatedControl( Panel *control )
{
	if ( control == this )
		control = NULL;
	_associate = control;
}

void Label::OnRequestFocus( VPANEL subFocus, VPANEL defaultPanel )
{
	if ( _associate && GetVPanel() == subFocus && !IsBuildModeActive() )
	{
		_associate->RequestFocus( 0 );
	}
	else
	{
		Panel::OnRequestFocus( subFocus, defaultPanel );
	}
}

void Label::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	if ( _fontOverrideName )
	{
		SetFont( pScheme->GetFontEx( _fontOverrideName, IsProportional(), IsHDProportional() ) );
	}
	if ( !GetFont() )
	{
		SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	}
	if ( m_bWrap )
	{
		int wide, tall;
		GetSize( wide, tall );
		wide -= _textInset[0];
		_textImage->SetSize( wide, tall );
		_textImage->RecalculateNewLinePositions();
	}
	else
	{
		int wide, tall;
		_textImage->GetContentSize( wide, tall );
		_textImage->SetSize( wide, tall );
	}
	for ( int i = 0; i < _imageDar.Count(); i++ )
	{
		IImage *image = _imageDar[i].image;
		if ( image && i != _textImageIndex )
		{
			_imageDar[i].image = NULL;
		}
	}
	SetDisabledFgColor1( GetSchemeColor( "DisabledFgColor1", pScheme ) );
	SetDisabledFgColor2( GetSchemeColor( "DisabledFgColor2", pScheme ) );
	SetBgColor( GetSchemeColor( "LabelBgColor", pScheme ) );
	switch ( _textColorState )
	{
	case CS_DULL:
		SetFgColor( GetSchemeColor( "LabelDimText", pScheme ) );
		break;
	case CS_BRIGHT:
		SetFgColor( GetSchemeColor( "BrightControlText", pScheme ) );
		break;
	case CS_LIGHT:
		SetFgColor( GetSchemeColor( "BrightBaseText", pScheme ) );
		break;
	default:
		SetFgColor( GetSchemeColor( "BaseText", pScheme ) );
		break;
	}
	_associateColor = GetSchemeColor( "BrightControlText", pScheme );
}

void Label::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	char buf[256];
	_textImage->GetUnlocalizedText( buf, 255 );
	if ( !strncasecmp( buf, "#var_", 5 ) )
	{
		outResourceData->SetString( "labelText", buf + 5 );
	}
	else
	{
		outResourceData->SetString( "labelText", buf );
	}
	const char *alignmentString = "west";
	switch ( _contentAlignment )
	{
	case a_northwest: alignmentString = "north-west"; break;
	case a_north: alignmentString = "north"; break;
	case a_northeast: alignmentString = "north-east"; break;
	case a_west: alignmentString = "west"; break;
	case a_center: alignmentString = "center"; break;
	case a_east: alignmentString = "east"; break;
	case a_southwest: alignmentString = "south-west"; break;
	case a_south: alignmentString = "south"; break;
	case a_southeast: alignmentString = "south-east"; break;
	default: break;
	}
	outResourceData->SetString( "textAlignment", alignmentString );
	if ( _associate )
	{
		outResourceData->SetString( "associate", _associate->GetName() );
	}
	outResourceData->SetInt( "dulltext", _textColorState == CS_DULL );
	outResourceData->SetInt( "brighttext", _textColorState == CS_BRIGHT );
	if ( _fontOverrideName )
	{
		outResourceData->SetString( "font", _fontOverrideName );
	}
	outResourceData->SetInt( "wrap", m_bWrap );
}

void Label::ApplySettings( KeyValues *inResourceData )
{
	Panel::ApplySettings( inResourceData );
	const char *labelText = inResourceData->GetString( "labelText", NULL );
	if ( labelText )
	{
		if ( labelText[0] == '%' && labelText[strlen( labelText ) - 1] == '%' )
		{
			wchar_t unicodeVar[256];
			char var[256];
			localize()->ConvertANSIToUnicode( labelText, unicodeVar, sizeof( unicodeVar ) );
			snprintf( var, sizeof( var ), "#var_%s", labelText );
			localize()->AddString( var + 1, unicodeVar, "" );
			SetText( var );
		}
		else
		{
			SetText( labelText );
		}
	}
	const char *alignmentString = inResourceData->GetString( "textAlignment", "" );
	int align = -1;
	if ( !strcasecmp( alignmentString, "north-west" ) )
	{
		align = a_northwest;
	}
	else if ( !strcasecmp( alignmentString, "north" ) )
	{
		align = a_north;
	}
	else if ( !strcasecmp( alignmentString, "north-east" ) )
	{
		align = a_northeast;
	}
	else if ( !strcasecmp( alignmentString, "west" ) )
	{
		align = a_west;
	}
	else if ( !strcasecmp( alignmentString, "center" ) )
	{
		align = a_center;
	}
	else if ( !strcasecmp( alignmentString, "east" ) )
	{
		align = a_east;
	}
	else if ( !strcasecmp( alignmentString, "south-west" ) )
	{
		align = a_southwest;
	}
	else if ( !strcasecmp( alignmentString, "south" ) )
	{
		align = a_south;
	}
	else if ( !strcasecmp( alignmentString, "south-east" ) )
	{
		align = a_southeast;
	}
	if ( align >= 0 )
	{
		SetContentAlignment( (Alignment)align );
	}
	const char *associateName = inResourceData->GetString( "associate", "" );
	if ( *associateName )
	{
		_associateName = new char[strlen( associateName ) + 1];
		strcpy( _associateName, associateName );
	}
	if ( inResourceData->GetInt( "dulltext", 0 ) == 1 )
	{
		SetTextColorState( CS_DULL );
	}
	else if ( inResourceData->GetInt( "brighttext", 0 ) == 1 )
	{
		SetTextColorState( CS_BRIGHT );
	}
	else
	{
		SetTextColorState( CS_NORMAL );
	}
	const char *overrideFont = inResourceData->GetString( "font", "" );
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	if ( *overrideFont )
	{
		if ( _fontOverrideName )
		{
			delete [] _fontOverrideName;
		}
		_fontOverrideName = new char[strlen( overrideFont ) + 1];
		strcpy( _fontOverrideName, overrideFont );
		SetFont( pScheme->GetFontEx( _fontOverrideName, IsProportional(), IsHDProportional() ) );
	}
	else if ( _fontOverrideName )
	{
		delete [] _fontOverrideName;
		_fontOverrideName = NULL;
		SetFont( pScheme->GetFontEx( "Default", IsProportional(), IsHDProportional() ) );
	}
	bool bWrapText = inResourceData->GetInt( "wrap", 0 ) > 0;
	SetWrap( bWrapText );
	InvalidateLayout( true, false );
}

const char *Label::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string labelText, string associate, alignment textAlignment, int wrap, int dulltext, int brighttext, string font", Panel::GetDescription() );
	return buf;
}

void Label::PerformLayout()
{
	int wide, tall;
	GetSize( wide, tall );
	wide -= _textInset[0];
	if ( _imageDar.Count() == 1 && _textImageIndex == 0 )
	{
		if ( m_bWrap )
		{
			int twide, ttall;
			_textImage->GetContentSize( twide, ttall );
			_textImage->SetSize( wide, ttall );
		}
		else
		{
			int twide, ttall;
			_textImage->GetContentSize( twide, ttall );
			if ( wide < twide )
				_textImage->SetSize( wide, ttall );
			else
				_textImage->SetSize( twide, ttall );
		}
		return;
	}
	if ( _textImageIndex < 0 ) return;
	int widthOfImages = 0;
	for ( int i = 0; i < _imageDar.Count(); i++ )
	{
		TImageInfo &imageInfo = _imageDar[i];
		IImage *image = imageInfo.image;
		if ( !image || i == _textImageIndex ) continue;
		int iWide, iTall;
		image->GetSize( iWide, iTall );
		if ( m_bProportionalScaleImages ) iWide = GetProportionalScaledValue( iWide );
		widthOfImages += iWide;
	}
	int spaceAvail = wide - widthOfImages;
	if ( spaceAvail < 0 ) return;
	int twide, ttall;
	_textImage->GetSize( twide, ttall );
	_textImage->SetSize( spaceAvail, ttall );
}

void Label::SetWrap( bool bWrap )
{
	m_bWrap = bWrap;
	_textImage->SetWrap( bWrap );
}
