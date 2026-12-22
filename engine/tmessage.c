#include "quakedef.h"
#ifdef HW_ENGINE
#include "draw.h"
#include "vgui2/text_draw.h"
#include "cdll_int.h"
#endif

#define MAX_MESSAGES 1000
#define MAX_MESSAGE_NAME_HEAP 16384
#define MAX_NETWORK_MESSAGES 4

client_textmessage_t gMessageParms;
client_textmessage_t *gMessageTable = NULL;
int gMessageTableCount = 0;
char gNetworkTextMessageBuffer[MAX_NETWORK_MESSAGES][512];
const char *gNetworkMessageNames[MAX_NETWORK_MESSAGES] =
{
	"__NETMESSAGE__1", "__NETMESSAGE__2", "__NETMESSAGE__3", "__NETMESSAGE__4"
};

client_textmessage_t gNetworkTextMessage[MAX_NETWORK_MESSAGES] =
{
	{ 0, 255, 255, 255, 255, 255, 255, 255, 255, -1, -1, 0, 0, 0, 0, "__NETMESSAGE__1", gNetworkTextMessageBuffer[0] }
};

char *memfgets( byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize )
{
	int filePos = *pFilePos;
	int i, last, stop;

	if ( !pMemFile || !pBuffer || filePos >= fileSize )
		return NULL;

	last = fileSize;
	if ( fileSize - filePos >= bufferSize )
		last = filePos + bufferSize - 1;

	stop = 0;
	i = filePos;
	while ( i < last && !stop )
	{
		if ( pMemFile[i] == '\n' )
			stop = 1;
		i++;
	}

	if ( i != filePos )
	{
		int size = i - filePos;
		Q_memcpy( pBuffer, pMemFile + filePos, size );
		if ( size < bufferSize )
			pBuffer[size] = 0;
		*pFilePos = i;
		return pBuffer;
	}
	return NULL;
}

int IsComment( char *pText )
{
	if ( pText )
	{
		int length = Q_strlen( pText );

		if ( length >= 2 && pText[0] == '/' && pText[1] == '/' )
			return 1;

		if ( length > 0 )
			return 0;
	}
	return 1;
}

int IsStartOfText( char *pText )
{
	return pText && *pText == '{';
}

int IsEndOfText( char *pText )
{
	return pText && *pText == '}';
}

int IsWhiteSpace( char space )
{
	return space == ' ' || space == '\t' || space == '\n' || space == '\r';
}

const char *SkipSpace( const char *pText )
{
	if ( pText )
	{
		int pos = 0;
		while ( pText[pos] && IsWhiteSpace( pText[pos] ) )
			pos++;
		return pText + pos;
	}
	return NULL;
}

const char *SkipText( const char *pText )
{
	if ( pText )
	{
		int pos = 0;
		while ( pText[pos] && !IsWhiteSpace( pText[pos] ) )
			pos++;
		return pText + pos;
	}
	return NULL;
}

int ParseFloats( const char *pText, float *pFloat, int count )
{
	const char *pTemp = pText;
	int index = 0;
	while ( pTemp && count > 0 )
	{
		pTemp = SkipText( pTemp );
		pTemp = SkipSpace( pTemp );
		if ( pTemp )
		{
			pFloat[index] = Q_atof( pTemp );
			count--;
			index++;
		}
	}
	return count == 0;
}

void TrimSpace( const char *source, char *dest )
{
	int start, end, length;

	length = Q_strlen( source );
	start = 0;
	while ( source[start] && IsWhiteSpace( source[start] ) )
		start++;
	end = length - 1;
	while ( end > 0 && IsWhiteSpace( source[end] ) )
		end--;

	length = end + 1 - start;
	if ( length > 0 )
		Q_strncpy( dest, source + start, length );
	else
		length = 0;

	dest[length] = 0;
}

int IsToken( const char *pText, const char *pTokenName )
{
	if ( !pText || !pTokenName )
		return 0;
	if ( !Q_strnicmp( pText + 1, pTokenName, Q_strlen( pTokenName ) ) )
		return 1;
	return 0;
}

int ParseDirective( const char *pText )
{
	if ( pText && *pText == '$' )
	{
		float tempFloat[8];

		if ( IsToken( pText, "position" ) )
		{
			if ( ParseFloats( pText, tempFloat, 2 ) )
			{
				gMessageParms.x = tempFloat[0];
				gMessageParms.y = tempFloat[1];
			}
		}
		else if ( IsToken( pText, "effect" ) )
		{
			if ( ParseFloats( pText, tempFloat, 1 ) )
				gMessageParms.effect = (int)tempFloat[0];
		}
		else if ( IsToken( pText, "fxtime" ) )
		{
			if ( ParseFloats( pText, tempFloat, 1 ) )
				gMessageParms.fxtime = tempFloat[0];
		}
		else if ( IsToken( pText, "color2" ) )
		{
			if ( ParseFloats( pText, tempFloat, 3 ) )
			{
				gMessageParms.r2 = (byte)tempFloat[0];
				gMessageParms.g2 = (byte)tempFloat[1];
				gMessageParms.b2 = (byte)tempFloat[2];
			}
		}
		else if ( IsToken( pText, "color" ) )
		{
			if ( ParseFloats( pText, tempFloat, 3 ) )
			{
				gMessageParms.r1 = (byte)tempFloat[0];
				gMessageParms.g1 = (byte)tempFloat[1];
				gMessageParms.b1 = (byte)tempFloat[2];
			}
		}
		else if ( IsToken( pText, "fadein" ) )
		{
			if ( ParseFloats( pText, tempFloat, 1 ) )
				gMessageParms.fadein = tempFloat[0];
		}
		else if ( IsToken( pText, "fadeout" ) )
		{
			if ( ParseFloats( pText, tempFloat, 3 ) )
				gMessageParms.fadeout = tempFloat[0];
		}
		else if ( IsToken( pText, "holdtime" ) )
		{
			if ( ParseFloats( pText, tempFloat, 3 ) )
				gMessageParms.holdtime = tempFloat[0];
		}
		else
			Con_DPrintf( "Unknown token: %s\n", pText );
		return 1;
	}
	return 0;
}

static void TextMessageParse( byte *pMemFile, int fileSize )
{
	char buf[512], trim[512];
	char *pCurrentText, *pNameHeap;
	char currentName[512], nameHeap[MAX_MESSAGE_NAME_HEAP];
	int lastNamePos = 0;
	int mode = 0;
	int lineNumber = 0, filePos = 0, lastLinePos = 0;
	int messageCount = 0;
	client_textmessage_t textMessages[MAX_MESSAGES];
	int i, nameHeapSize, textHeapSize, messageSize, nameOffset;

	while ( memfgets( pMemFile, fileSize, &filePos, buf, sizeof( buf ) ) )
	{
		if ( messageCount >= MAX_MESSAGES )
			Sys_Error( "tmessage::TextMessageParse : messageCount>=MAX_MESSAGES" );

		TrimSpace( buf, trim );
		switch ( mode )
		{
		case 0:
			if ( !IsComment( trim ) && !ParseDirective( trim ) )
			{
				if ( IsStartOfText( trim ) )
				{
					mode = 1;
					pCurrentText = (char *)pMemFile + filePos;
				}
				else if ( IsEndOfText( trim ) )
				{
					Con_DPrintf( "Unexpected '}' found, line %d\n", lineNumber );
					return;
				}
				else
				{
					Q_strncpy( currentName, trim, sizeof( currentName ) - 1 );
					currentName[sizeof( currentName ) - 1] = 0;
				}
			}
			break;

		case 1:
			if ( IsEndOfText( trim ) )
			{
				int length = Q_strlen( currentName );
				if ( lastNamePos + length > MAX_MESSAGE_NAME_HEAP )
				{
					Con_DPrintf( "Error parsing file!  length > %i bytes\n", MAX_MESSAGE_NAME_HEAP );
					return;
				}

				Q_strcpy( nameHeap + lastNamePos, currentName );
				pMemFile[lastLinePos - 1] = 0;
				textMessages[messageCount] = gMessageParms;
				textMessages[messageCount].pName = nameHeap + lastNamePos;
				lastNamePos += Q_strlen( currentName ) + 1;
				textMessages[messageCount].pMessage = pCurrentText;
				messageCount++;
				mode = 0;
			}
			else if ( IsStartOfText( trim ) )
			{
				Con_DPrintf( "Unexpected '{' found, line %d\n", lineNumber );
				return;
			}
			break;
		}

		lineNumber++;
		lastLinePos = filePos;
	}

	Con_DPrintf( "Parsed %d text messages\n", messageCount );
	nameHeapSize = lastNamePos;
	textHeapSize = 0;
	for ( i = 0; i < messageCount; i++ )
		textHeapSize += Q_strlen( textMessages[i].pMessage ) + 1;

	messageSize = messageCount * sizeof( client_textmessage_t );
	gMessageTable = (client_textmessage_t *)Mem_Malloc( nameHeapSize + textHeapSize + messageSize );
	Q_memcpy( gMessageTable, textMessages, messageSize );

	pNameHeap = (char *)gMessageTable + messageSize;
	Q_memcpy( pNameHeap, nameHeap, nameHeapSize );
	nameOffset = pNameHeap - gMessageTable[0].pName;
	pCurrentText = pNameHeap + nameHeapSize;

	for ( i = 0; i < messageCount; i++ )
	{
		gMessageTable[i].pName += nameOffset;
		Q_strcpy( pCurrentText, gMessageTable[i].pMessage );
		gMessageTable[i].pMessage = pCurrentText;
		pCurrentText += Q_strlen( pCurrentText ) + 1;
	}
	gMessageTableCount = messageCount;
}

void TextMessageShutdown( void )
{
	if ( gMessageTable )
	{
		Mem_Free( gMessageTable );
		gMessageTable = NULL;
	}
}

void TextMessageInit( void )
{
	int fileSize;
	byte *pMemFile;
	if ( gMessageTable )
	{
		Mem_Free( gMessageTable );
		gMessageTable = NULL;
	}
	pMemFile = COM_LoadTempFile( "titles.txt", &fileSize );
	if ( pMemFile )
		TextMessageParse( pMemFile, fileSize );
}

#ifdef HW_ENGINE
extern client_textmessage_t tm_demomessage;

void SetDemoMessage( const char *pszMessage, float fFadeInTime, float fFadeOutTime, float fHoldTime )
{
	if ( pszMessage && *pszMessage )
	{
		Q_strcpy( (char *)tm_demomessage.pMessage, pszMessage );
		tm_demomessage.fadein = fFadeInTime;
		tm_demomessage.fadeout = fFadeOutTime;
		tm_demomessage.holdtime = fHoldTime;
	}
}
#endif

client_textmessage_t *TextMessageGet( const char *pName )
{
	int i;
	g_engdstAddrs.pfnTextMessageGet( &pName );
#ifdef HW_ENGINE
	if ( !Q_stricmp( pName, "__DEMOMESSAGE__" ) )
		return &tm_demomessage;
#endif
	if ( !Q_stricmp( pName, "__NETMESSAGE__1" ) )
		return &gNetworkTextMessage[0];
	if ( !Q_stricmp( pName, "__NETMESSAGE__2" ) )
		return &gNetworkTextMessage[1];
	if ( !Q_stricmp( pName, "__NETMESSAGE__3" ) )
		return &gNetworkTextMessage[2];
	if ( !Q_stricmp( pName, "__NETMESSAGE__4" ) )
		return &gNetworkTextMessage[3];
	if ( !gMessageTable )
		return NULL;

	for ( i = 0; i < gMessageTableCount; i++ )
		if ( !Q_stricmp( pName, gMessageTable[i].pName ) )
			return &gMessageTable[i];
	return NULL;
}

#ifdef HW_ENGINE
int TextMessageDrawCharacter( int x, int y, int number, int r, int g, int b )
{
	RecEngTextMessageDrawCharacter( x, y, number, r, g, b );
	if ( !r && !g && !b )
		return 0;
	return Draw_MessageCharacterAdd( x, y, number, r, g, b, VGUI2_GetCreditsFont() );
}
#endif
