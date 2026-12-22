#include <VGUI_DataInputStream.h>

using namespace vgui;

DataInputStream::DataInputStream( InputStream *is )
{
	_is = is;
}

void DataInputStream::seekStart( bool &success )
{
	if ( !_is )
	{
		success = false;
		return;
	}
	_is->seekStart( success );
}

int DataInputStream::getAvailable( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	return _is->getAvailable( success );
}

void DataInputStream::seekEnd( bool &success )
{
	if ( !_is )
	{
		success = false;
		return;
	}
	_is->seekEnd( success );
}

void DataInputStream::seekRelative( int count, bool &success )
{
	if ( !_is )
	{
		success = false;
		return;
	}
	_is->seekRelative( count, success );
}

void DataInputStream::readUChar( uchar *buf, int count, bool &success )
{
	if ( !_is )
	{
		success = false;
		return;
	}
	_is->readUChar( buf, count, success );
}

void DataInputStream::close( bool &success )
{
	if ( !_is )
	{
		success = false;
		return;
	}
	_is->close( success );
}

void DataInputStream::close()
{
	bool success;
	close( success );
}

bool DataInputStream::readBool( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	if ( _is->readUChar( success ) )
		return true;
	else
		return false;
}

char DataInputStream::readChar( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	return (char)_is->readUChar( success );
}

uchar DataInputStream::readUChar( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	return _is->readUChar( success );
}

short DataInputStream::readShort( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	short ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

int DataInputStream::readInt( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	int ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

uint DataInputStream::readUInt( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	uint ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

long int DataInputStream::readLong( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	long ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}
ushort DataInputStream::readUShort( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	ushort ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

ulong DataInputStream::readULong( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	ulong ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

float DataInputStream::readFloat( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	float ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

double DataInputStream::readDouble( bool &success )
{
	if ( !_is )
	{
		success = false;
		return 0;
	}
	double ret;
	_is->readUChar( (uchar *)&ret, sizeof( ret ), success );
	return ret;
}

void DataInputStream::readLine( char *buf, int bufLen, bool &success )
{

	if ( !_is )
	{
		success = false;
		return;
	}
	uchar ch;
	for ( int i = 0; i < bufLen; i++ )
	{
		buf[i] = 0;
		_is->readUChar( &ch, 1, success );
		if ( !success )
			return;
		if ( ch == '\n' )
			return;
		buf[i] = ch;
	}
	// A full buffer has no trailing zero. Discard the remainder of the line.
	while ( true )
	{
		_is->readUChar( &ch, 1, success );
		if ( !success )
			return;
		if ( ch == '\n' )
			return;
	}
}
