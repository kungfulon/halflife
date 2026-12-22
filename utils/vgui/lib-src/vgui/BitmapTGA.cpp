#include <VGUI_BitmapTGA.h>
#include <VGUI_DataInputStream.h>
#include <limits.h>

using namespace vgui;

BitmapTGA::BitmapTGA( InputStream *is, bool invertAlpha )
{
	loadTGA( is, invertAlpha );
}

bool BitmapTGA::loadTGA( InputStream *is, bool invertAlpha )
{
	if ( !is )
		return false;
	DataInputStream dis( is );
	bool success = false;
	uchar id_length = dis.readUChar( success );
	if ( !success )
		return false;
	uchar colormap_type = dis.readUChar( success );
	if ( !success )
		return false;
	uchar image_type = dis.readUChar( success );
	if ( !success )
		return false;
	ushort colormap_index = dis.readUShort( success );
	if ( !success )
		return false;
	ushort colormap_length = dis.readUShort( success );
	if ( !success )
		return false;
	uchar colormap_size = dis.readUChar( success );
	if ( !success )
		return false;
	ushort x_origin = dis.readUShort( success );
	if ( !success )
		return false;
	ushort y_origin = dis.readUShort( success );
	if ( !success )
		return false;
	int wide = dis.readUShort( success );
	if ( !success )
		return false;
	int tall = dis.readUShort( success );
	if ( !success )
		return false;
	uchar pixel_size = dis.readUChar( success );
	if ( !success )
		return false;
	uchar attributes = dis.readUChar( success );
	if ( !success )
		return false;

	if ( ( image_type != 2 && image_type != 10 ) || colormap_type != 0 )
		return false;
	if ( pixel_size != 24 && pixel_size != 32 )
		return false;
	if ( wide * tall > INT_MAX / 4 )
		return false;
	setSize( wide, tall );
	if ( !_rgba )
		return false;
	if ( id_length )
		dis.seekRelative( id_length, success );

	int column, row;
	uchar *ptr;
	// Preserve the distinct alpha conventions of literal and packet images.
	if ( image_type == 2 )
	{
		for ( row = tall - 1; row >= 0; row-- )
		{
			ptr = _rgba + row * wide * 4;
			for ( column = 0; column < wide; column++ )
			{
				switch ( pixel_size )
				{
				case 24:
					ptr[2] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[1] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[0] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[3] = 255;
					ptr += 4;
					break;
				case 32:
					ptr[2] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[1] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[0] = dis.readUChar( success );
					if ( !success )
						return false;
					ptr[3] = 255 - dis.readUChar( success );
					if ( !success )
						return false;
					if ( invertAlpha )
						ptr[3] = 255 - ptr[3];
					ptr += 4;
					break;
				}
			}
		}
	}
	else
	{
		uchar packetHeader, packetSize, j, color[4];
		for ( row = tall - 1; row >= 0; row-- )
		{
			ptr = _rgba + row * wide * 4;
			for ( column = 0; column < wide; )
			{
				packetHeader = dis.readUChar( success );
				if ( !success )
					return false;
				packetSize = 1 + ( packetHeader & 0x7f );
				if ( packetHeader & 0x80 )
				{
					switch ( pixel_size )
					{
					case 24:
						color[2] = dis.readUChar( success );
						if ( !success )
							return false;
						color[1] = dis.readUChar( success );
						if ( !success )
							return false;
						color[0] = dis.readUChar( success );
						if ( !success )
							return false;
						color[3] = 255;
						if ( invertAlpha )
							color[3] = 255 - color[3];
						break;
					case 32:
						color[2] = dis.readUChar( success );
						if ( !success )
							return false;
						color[1] = dis.readUChar( success );
						if ( !success )
							return false;
						color[0] = dis.readUChar( success );
						if ( !success )
							return false;
						color[3] = dis.readUChar( success );
						if ( !success )
							return false;
						if ( invertAlpha )
							color[3] = 255 - color[3];
						break;
					}

					for ( j = 0; j < packetSize; j++ )
					{
						ptr[0] = color[0];
						ptr[1] = color[1];
						ptr[2] = color[2];
						ptr[3] = color[3];
						ptr += 4;

						column++;
						if ( column == wide )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
								return true;
							ptr = _rgba + row * wide * 4;
						}
					}
				}
				else
				{
					for ( j = 0; j < packetSize; j++ )
					{
						switch ( pixel_size )
						{
						case 24:
							ptr[2] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[1] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[0] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[3] = 255;
							if ( invertAlpha )
								ptr[3] = 255 - ptr[3];
							ptr += 4;
							break;
						case 32:
							ptr[2] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[1] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[0] = dis.readUChar( success );
							if ( !success )
								return false;
							ptr[3] = dis.readUChar( success );
							if ( !success )
								return false;
							if ( invertAlpha )
								ptr[3] = 255 - ptr[3];
							ptr += 4;
							break;
						}

						column++;
						if ( column == wide )
						{
							column = 0;
							if ( row > 0 )
								row--;
							else
								return true;
							ptr = _rgba + row * wide * 4;
						}
					}
				}
			}
		}
	}
	return true;
}
