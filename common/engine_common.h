#ifndef HL_ENGINE_COMMON_H
#define HL_ENGINE_COMMON_H

// Some common and server units need only the shared interfaces in
// hardware builds. These restrictions omit unused declarations and
// preserve the layout selected by model.h.
#ifdef HW_ENGINE
#if defined( HL_BSP_HEADER_ONLY ) || defined( HL_BSP_COLLISION_ONLY )
#define HL_ENGINE_BRUSH_ONLY
#define HL_ENGINE_NO_BSP_TEXTURES
#endif
#ifdef HL_ENGINE_BRUSH_ONLY
#define HL_ENGINE_CORE_ONLY
#endif
#endif

#include "compiler.h"
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include "archtypes.h"

#ifndef __cplusplus
typedef _Bool bool;
#endif
typedef wchar_t uchar32;
typedef int BOOL;
typedef struct cache_user_s cache_user_t;

#ifdef __cplusplus
extern "C" {
#endif

#include "mathlib.h"
#include "const.h"
#include "usercmd.h"
#include "filesystem_internal.h"

#define FSB_ALLOWOVERFLOW 1
#define FSB_OVERFLOWED 2

typedef struct sizebuf_s sizebuf_t;

struct sizebuf_s
{
	const char *buffername;
	unsigned short flags;
	byte *data;
	int maxsize;
	int cursize;
};

typedef struct
{
	qboolean bUsed;
	float fTime;
	int nBytesRemaining;
} downloadtime_t;

typedef struct
{
	qboolean doneregistering;
	int percent;
	qboolean downloadrequested;
	downloadtime_t rgStats[8];
	int nCurStat;
	int nTotalSize;
	int nTotalToTransfer;
	int nRemainingToTransfer;
	float fLastStatusUpdate;
	qboolean custom;
} incomingtransfer_t;

extern double realtime;
extern qboolean g_bIsDedicatedServer;
int build_number( void );

// Engine declarations from common/common.h for use alongside the SDK.
extern char gpszVersionString[32];
extern char gpszProductString[32];
char *va( char *format, ... );
void *SZ_GetSpace( sizebuf_t *buf, int length );
void SZ_Alloc( const char *name, sizebuf_t *buf, int startsize );
void SZ_Clear( sizebuf_t *buf );
qboolean SZ_HasSpace( sizebuf_t *buf, int length );
void SZ_Write( sizebuf_t *buf, const void *data, int length );
void SZ_Print( sizebuf_t *buf, const char *data );
extern short int (*BigShort)(short int);
extern short int (*LittleShort)(short int);
extern int32 (*BigLong)(int32);
extern int32 (*LittleLong)(int32);
extern float (*LittleFloat)(float);
unsigned char COM_Nibble( char c );
int MSG_ReadOneBit( void );
qboolean MSG_IsBitReading( void );
int MSG_ReadChar( void );
void MSG_WriteOneBit( int nValue );
qboolean MSG_IsBitWriting( void );
char *Q_strrchr( char *s, char c );
int Q_FileNameCmp( char *file1, char *file2 );
uint64 Q_strtoull( char *str );
qboolean Q_striprefix( const char *str, const char *prefix );
char *COM_BinPrintf( unsigned char *buf, int nLen );
void COM_ExtendedExplainDisconnection( qboolean bPrint, char *fmt, ... );
void MSG_WriteUsercmd( sizebuf_t *buf, usercmd_t *to, usercmd_t *from );
uint32 MSG_PeekBits( int numbits );
char *MSG_ReadBitString( void );
float MSG_ReadBitCoord( void );
void MSG_ReadBitVec3Coord( vec_t *fa );
float MSG_ReadCoord( sizebuf_t *sb );
void MSG_ReadVec3Coord( sizebuf_t *sb, float *fa );
int MSG_ReadWord( void );
float MSG_ReadFloat( void );
void MSG_SkipString( void );
float MSG_ReadAngle( void );
float MSG_ReadHiresAngle( void );
void MSG_WriteBitCoord( const float f );
void MSG_WriteVec3Coord( sizebuf_t *sb, const float *fa );
void MSG_WriteChar( sizebuf_t *sb, int c );
void MSG_WriteByte( sizebuf_t *sb, int c );
void MSG_WriteShort( sizebuf_t *sb, int c );
void MSG_WriteWord( sizebuf_t *sb, int c );
void MSG_WriteLong( sizebuf_t *sb, int c );
void MSG_WriteFloat( sizebuf_t *sb, float f );
void MSG_WriteString( sizebuf_t *sb, const char *s );
void MSG_WriteBuf( sizebuf_t *sb, int iSize, void *buf );
void MSG_WriteAngle( sizebuf_t *sb, float f );
void MSG_WriteHiresAngle( sizebuf_t *sb, float f );
extern int msg_readcount;
extern qboolean msg_badread;
void MSG_BeginReading( void );
int MSG_ReadByte( void );
int MSG_ReadShort( void );
int MSG_ReadLong( void );
char *MSG_ReadString( void );
char *MSG_ReadStringLine( void );
int MSG_ReadBuf( int iSize, void *pbuf );
void MSG_ReadUsercmd( usercmd_t *to, usercmd_t *from );
void MSG_StartBitWriting( sizebuf_t *buf );
void MSG_EndBitWriting( sizebuf_t *buf );
void MSG_StartBitReading( sizebuf_t *buf );
void MSG_EndBitReading( sizebuf_t *buf );
int MSG_CurrentBit( void );
void MSG_WriteBits( uint32 data, int numbits );
void MSG_WriteBitString( const char *p );
void MSG_WriteSBits( int data, int numbits );
void MSG_WriteBitAngle( float fAngle, int numbits );
void MSG_WriteBitData( void *src, int length );
int MSG_ReadSBits( int numbits );
uint32 MSG_ReadBits( int numbits );
float MSG_ReadBitAngle( int numbits );
int MSG_ReadBitData( void *dest, int length );
void MSG_WriteBitVec3Coord( const vec_t *fa );
void MSG_WriteCoord( sizebuf_t *sb, const float f );
void Q_memset( void *dest, int fill, int count );
void Q_memcpy( void *dest, const void *src, int count );
int Q_memcmp( void *m1, void *m2, int count );
void Q_strcpy( char *dest, const char *src );
char *Q_strlwr( char *src );
void Q_strncpy( char *dest, const char *src, int count );
void Q_strncpy_s( char *dest, const char *src, int count );
int Q_strlen( const char *str );
void Q_strcat( char *dest, char *src );
int Q_strcmp( const char *s1, const char *s2 );
int Q_strncmp( const char *s1, const char *s2, int count );
int Q_strcasecmp( const char *s1, const char *s2 );
int Q_strncasecmp( const char *s1, const char *s2, int n );
int Q_atoi( const char *str );
float Q_atof( const char *str );
int Q_stricmp( const char *s1, const char *s2 );
int Q_strnicmp( const char *s1, const char *s2, int n );
char *Q_strstr( const char *s1, const char *search );
void COM_HexConvert( const char *pszInput, int nInputLength, unsigned char *pOutput );
extern char com_token[2048];
qboolean COM_HasFileExtension( char *in, char *ext );
void COM_BitOpsInit( void );
char *COM_SkipPath( char *pathname );
char *COM_FileExtension( char *in );
void COM_AddExtension( char *path, char *extension, int size );
char *COM_ParseLine( char *data );
char *vstr( vec_t *v );
int memsearch( byte *start, int count, int search );
void COM_StripTrailingSlash( char *ppath );
void COM_ParseDirectoryFromCmd( const char *pCmdName, char *pDirName, int nLen, const char *pDefault );
void COM_UnMunge3( unsigned char *data, int len, int seq );
unsigned int COM_GetApproxWavePlayLength( const char *filepath );
extern char com_cmdline[256];
extern char com_clientfallback[260];
void COM_UngetToken( void );
char *COM_Parse( char *data );
int COM_TokenWaiting( char *buffer );
extern qboolean com_ignorecolons;
extern int com_argc;
extern char **com_argv;
int COM_CheckParm( char *parm );
void COM_Init( char *basedir );
void COM_InitArgv( int argc, char **argv );
void COM_Shutdown( void );
void COM_StripExtension( char *in, char *out );
char *COM_LastFileExtension( char *in );
void COM_DefaultExtension( char *path, char *extension );
extern char com_gamedir[260];
void COM_FixSlashes( char *pname );
void COM_FileBase( char *in, char *out );
char *COM_FileBase_s( char *in, char *out, int size );
extern char gszDisconnectReason[256];
extern char gszExtendedDisconnectReason[256];
extern qboolean gfExtendedError;
void COM_ExplainDisconnection( qboolean bPrint, char *fmt, ... );
int COM_EntsForPlayerSlots( int nPlayers );
void COM_Munge( unsigned char *data, int len, int seq );
void COM_UnMunge( unsigned char *data, int len, int seq );
void COM_Munge2( unsigned char *data, int len, int seq );
void COM_UnMunge2( unsigned char *data, int len, int seq );
void COM_Munge3( unsigned char *data, int len, int seq );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_COMMON_H
