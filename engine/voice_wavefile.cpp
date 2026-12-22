#include "quakedef.h"
#include "voice_wavefile.h"

static uint32 ReadDWord( FileHandle_t fp )
{
	uint32 ret;
	FS_Read( &ret, sizeof( ret ), 1, fp );
	return ret;
}

static unsigned short ReadWord( FileHandle_t fp )
{
	unsigned short ret;
	FS_Read( &ret, sizeof( ret ), 1, fp );
	return ret;
}

static void WriteDWord( FileHandle_t fp, uint32 val )
{
	FS_Write( &val, sizeof( val ), 1, fp );
}

static void WriteWord( FileHandle_t fp, unsigned short val )
{
	FS_Write( &val, sizeof( val ), 1, fp );
}

bool ReadWaveFile( const char *pFilename, char *&pData, int &nDataBytes, int &wBitsPerSample, int &nChannels, int &nSamplesPerSec )
{
	FileHandle_t fp = FS_Open( pFilename, "rb" );
	if ( !fp )
		return false;

	FS_Seek( fp, 22, FILESYSTEM_SEEK_HEAD );
	nChannels = ReadWord( fp );
	nSamplesPerSec = ReadDWord( fp );
	FS_Seek( fp, 34, FILESYSTEM_SEEK_HEAD );
	wBitsPerSample = ReadWord( fp );
	FS_Seek( fp, 40, FILESYSTEM_SEEK_HEAD );
	nDataBytes = ReadDWord( fp );
	// The engine consumes this extra word before copying the sample data.
	ReadDWord( fp );
	pData = new char[nDataBytes];
	if ( !pData )
	{
		FS_Close( fp );
		return false;
	}
	FS_Read( pData, nDataBytes, 1, fp );
	FS_Close( fp );
	return true;
}

bool WriteWaveFile( const char *pFilename, const char *pData, int nBytes, int wBitsPerSample, int nChannels, int nSamplesPerSec )
{
	FileHandle_t fp = FS_Open( pFilename, "wb" );
	if ( !fp )
		return false;

	FS_Write( "RIFF", 4, 1, fp );
	WriteDWord( fp, 0 );
	FS_Write( "WAVE", 4, 1, fp );

	FS_Write( "fmt ", 4, 1, fp );
	WriteDWord( fp, 16 );
	WriteWord( fp, 1 );
	WriteWord( fp, nChannels );
	WriteDWord( fp, nSamplesPerSec );
	WriteDWord( fp, wBitsPerSample / 8 * nChannels * nSamplesPerSec );
	WriteWord( fp, wBitsPerSample / 8 * nChannels );
	WriteWord( fp, wBitsPerSample );

	FS_Write( "data", 4, 1, fp );
	WriteDWord( fp, nBytes );
	FS_Write( pData, nBytes, 1, fp );

	uint32 dwVal = FS_Tell( fp ) - 8;
	FS_Seek( fp, 4, FILESYSTEM_SEEK_HEAD );
	WriteDWord( fp, dwVal );
	FS_Close( fp );
	return true;
}
