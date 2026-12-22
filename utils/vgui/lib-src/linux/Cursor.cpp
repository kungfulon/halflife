#include <VGUI_Cursor.h>
#include <VGUI_Bitmap.h>

using namespace vgui;

namespace
{
class CursorBitmap : public Bitmap
{
private:
	int _hotspot[2];

public:
	CursorBitmap( Cursor::DefaultCursor dc )
	{
		if ( dc == Cursor::dc_none )
			return;
		int wide = 16, tall = 16;
		_hotspot[0] = wide / 2;
		_hotspot[1] = tall / 2;
		setSize( wide, tall );
		int i, j;
		for ( i = 0; i < tall; i++ )
			for ( j = 0; j < wide; j++ )
				setRGBA( j, i, 0, 0, 0, 0 );
		for ( i = 0; i < wide; i++ )
			setRGBA( i, tall / 2, 0, 255, 0, 255 );
		for ( i = 0; i < tall; i++ )
			setRGBA( wide / 2, i, 0, 0, 255, 255 );
	}
	virtual void getHotspot( int &x, int &y )
	{
		x = _hotspot[0];
		y = _hotspot[1];
	}
};
} // namespace

Cursor::Cursor( Cursor::DefaultCursor dc )
{
	_dc = dc;
	// dc_none preserves the original unspecified hotspot.
	CursorBitmap *cursorBitmap = new CursorBitmap( _dc );
	int hx, hy;
	cursorBitmap->getHotspot( hx, hy );
	privateInit( cursorBitmap, hx, hy );
}
