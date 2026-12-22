#include <VGUI_FileInputStream.h>

using namespace vgui;

// The original seek calls pass the origin as the offset and report a nonzero result as success.
// Check success before using a read result. Closing leaves the FILE pointer unchanged.
FileInputStream::FileInputStream( const char *fileName, bool textMode )
{
	if ( textMode )
		_fp = fopen( fileName, "rt" );
	else
		_fp = fopen( fileName, "rb" );
}

void FileInputStream::seekStart( bool &success )
{
	if ( !_fp )
	{
		success = false;
		return;
	}
	if ( fseek( _fp, SEEK_SET, 0 ) )
		success = true;
	else
		success = false;
}

void FileInputStream::seekRelative( int count, bool &success )
{
	if ( !_fp )
	{
		success = false;
		return;
	}
	if ( fseek( _fp, SEEK_CUR, count ) )
		success = true;
	else
		success = false;
}

void FileInputStream::seekEnd( bool &success )
{
	if ( !_fp )
	{
		success = false;
		return;
	}
	if ( fseek( _fp, SEEK_END, 0 ) )
		success = true;
	else
		success = false;
}

int FileInputStream::getAvailable( bool &success )
{
	success = false;
	return 0;
}

uchar FileInputStream::readUChar( bool &success )
{
	if ( !_fp )
	{
		success = false;
		return 0;
	}
	uchar ret;
	if ( fread( &ret, sizeof( ret ), 1, _fp ) == 1 )
		success = true;
	else
		success = false;
	return ret;
}

void FileInputStream::readUChar( uchar *buf, int count, bool &success )
{
	if ( !_fp )
	{
		success = false;
		return;
	}
	if ( fread( buf, count, 1, _fp ) == 1 )
		success = true;
	else
		success = false;
}

void FileInputStream::close( bool &success )
{
	if ( !_fp )
	{
		success = false;
		return;
	}
	if ( fclose( _fp ) == 0 )
		success = true;
	else
		success = false;
}

void FileInputStream::close()
{
	bool success;
	close( success );
}
