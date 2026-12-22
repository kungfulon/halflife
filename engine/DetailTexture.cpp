#include "quakedef.h"

#ifdef SW_ENGINE
#include <vector>
#include "DetailTexture.h"

void DT_Initialize( void )
{
}

void DT_LoadDetailMapFile( char *levelName )
{
}

void DT_LoadDetailTexture( char *diffuseName, int diffuseId )
{
}

int DT_SetRenderState( int diffuseId )
{
	return 0;
}

void DT_SetTextureCoordinates( float u, float v )
{
}

void DT_ClearRenderState( void )
{
}

#else
#include <map>
#include <string>
#include <vector>
#include "GLQUAKE.H"
#include "DetailTexture.h"

extern "C"
{
qboolean LoadTGA2( char *szFilename, byte *buffer, int bufferSize, int *width, int *height, int errFail );
int GL_LoadTexture2( char *identifier, GL_TEXTURETYPE textureType, int width, int height, byte *data, qboolean mipmap, int iType, byte *pPal, int filter );
}

class DetailMap
{
	std::string _diffuseName;
	std::string _detailName;
	float _sScale;
	float _tScale;
	GLint _oglTextureId;
	GLint _oglDetailId;

public:
	DetailMap();
	DetailMap( const std::string &diffuseName, const std::string &detailName, float sScale, float tScale,
		GLint oglTextureId, GLint oglDetailId )
		: _diffuseName( diffuseName ), _detailName( detailName ), _sScale( sScale ), _tScale( tScale ),
		  _oglTextureId( oglTextureId ), _oglDetailId( oglDetailId )
	{
	}
	~DetailMap() {}

	const std::string getDiffuseName() { return _diffuseName; }
	const std::string getDetailName() { return _detailName; }
	float getSScale() { return _sScale; }
	float getTScale() { return _tScale; }
	GLint getOglTextureId() { return _oglTextureId; }
	GLint getOglDetailId() { return _oglDetailId; }

	void setDiffuseName( const std::string &name ) { _diffuseName = name; }
	void setDetailName( const std::string &name ) { _detailName = name; }
	void setSScale( float scale ) { _sScale = scale; }
	void setTScale( float scale ) { _tScale = scale; }
	void setOglTextureId( GLint id ) { _oglTextureId = id; }
	void setOglDetailId( GLint id ) { _oglDetailId = id; }
};

typedef enum
{
	PS_START = 0,
	PS_DIFFUSE_NAME = 1,
	PS_DETAIL_TEXTURE = 2,
	PS_S_SCALE_FACTOR = 3,
	PS_T_SCALE_FACTOR = 4,
	PS_ENTRY = 5,
	PS_ERROR = 6,
	PS_COMPLETE = 7,
} ParseState;


typedef enum
{
	LS_START = 0,
	LS_WHITE_SPACE = 1,
	LS_COMMENT = 2,
	LS_TOKEN = 3,
	LS_ERROR = 4,
	LS_COMPLETE = 5,
} LexerState;


static bool g_detailEnable;
static std::vector<DetailMap *> g_detailVector;
static std::map<int, DetailMap *> g_idMap;
static std::map<std::string, int> g_detailNameToIdMap;
static std::map<std::string, int> g_detailLoadFailedMap;
static bool g_demandLoad;
static bool g_detTexLoaded;
static std::string g_levelName;
static std::vector<std::pair<std::string, int> > g_decalTexIDs;

cvar_t r_detailtextures = { "r_detailtextures", "0", FCVAR_ARCHIVE };
cvar_t r_detailtexturessupported = { "r_detailtexturessupported", "1", FCVAR_SPONLY };
static bool detTexSupported;
static GLint lastDetTex = -1;
static GLfloat lastDetSScale = 1.0f;
static GLfloat lastDetTScale = 1.0f;

static char whiteSpace[] = { '\r', '\n', '\t', ' ' };
static char extraTokenCharacters[] = { '_', '.', '-', '/', '{', '~', '!', '+', '[', ']' };

// The recorded default is unused. Referencing it in the comparisons
// gives it a const-qualified debug type in Scout.
static GLint defaultID = -1;

void DT_Initialize( void )
{
	Cvar_RegisterVariable( &r_detailtextures );
	Cvar_RegisterVariable( &r_detailtexturessupported );
	qglSelectTextureSGIS( TEXTURE2_SGIS );
	qglEnable( GL_TEXTURE_2D );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_ARB );
	qglTexEnvf( GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, GL_MODULATE );
	qglTexEnvf( GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, 2.0f );
	qglDisable( GL_TEXTURE_2D );
	qglSelectTextureSGIS( TEXTURE0_SGIS );
	detTexSupported = true;
}

inline bool DT_IsWhiteSpace( char *cPtr )
{
	for ( int idx = 0; idx < (int)sizeof( whiteSpace ); idx++ )
	{
		if ( *cPtr == whiteSpace[idx] )
			return true;
	}
	return false;
}

inline bool DT_IsEnd( char *cPtr )
{
	return *cPtr == EOF;
}

inline bool DT_IsTokenCharacter( char *cPtr )
{
	if ( (*cPtr >= 'a' && *cPtr <= 'z') || (*cPtr >= 'A' && *cPtr <= 'Z') || (*cPtr >= '0' && *cPtr <= '9') )
		return true;

	for ( int idx = 0; idx < (int)sizeof( extraTokenCharacters ); idx++ )
	{
		if ( *cPtr == extraTokenCharacters[idx] )
			return true;
	}
	return false;
}

bool DT_GetToken( char *&cPtr, ParseState &parseState, std::string &token )
{
	char *sPtr, *ePtr;
	LexerState state = LS_START;
	while ( state != LS_ERROR && state != LS_COMPLETE )
	{
		switch ( state )
		{
		case LS_START:
			sPtr = ePtr = cPtr;
			state = LS_WHITE_SPACE;
			break;
		case LS_WHITE_SPACE:
			while ( DT_IsWhiteSpace( sPtr ) )
				sPtr++;
			ePtr = sPtr;
			if ( DT_IsEnd( sPtr ) )
			{
				state = LS_COMPLETE;
				parseState = PS_COMPLETE;
			}
			else
				state = LS_COMMENT;
			break;
		case LS_COMMENT:
			if ( *sPtr == '/' && sPtr[1] == '/' )
			{
				sPtr += 2;
				while ( !DT_IsEnd( sPtr ) && *sPtr != '\r' && *sPtr != '\n' )
					sPtr++;
				state = LS_WHITE_SPACE;
			}
			else
				state = LS_TOKEN;
			break;
		case LS_TOKEN:
			while ( DT_IsTokenCharacter( ePtr ) )
				ePtr++;
			if ( ePtr - sPtr )
			{
				token = std::string( sPtr, ePtr - sPtr );
			}
			else
			{
				parseState = PS_ERROR;
			}
			state = LS_COMPLETE;
			break;
		default:
			break;
		}
	}
	cPtr = ePtr;
	return parseState != PS_ERROR && parseState != PS_COMPLETE;
}

void DT_Parse( char *pBuffer )
{
	ParseState state;
	char *cPtr;
	std::string diffuseName, detailName, scaleFactorString;
	float sScaleFactor, tScaleFactor;
	state = PS_START;
	while ( state != PS_COMPLETE && state != PS_ERROR )
	{
		switch ( state )
		{
		case PS_START:
			cPtr = pBuffer;
			state = PS_DIFFUSE_NAME;
			break;
		case PS_DIFFUSE_NAME:
			if ( DT_GetToken( cPtr, state, diffuseName ) )
				state = PS_DETAIL_TEXTURE;
			break;
		case PS_DETAIL_TEXTURE:
			if ( DT_GetToken( cPtr, state, detailName ) )
				state = PS_S_SCALE_FACTOR;
			break;
		case PS_S_SCALE_FACTOR:
			if ( DT_GetToken( cPtr, state, scaleFactorString ) )
			{
				sScaleFactor = atof( scaleFactorString.c_str() );
				state = PS_T_SCALE_FACTOR;
			}
			break;
		case PS_T_SCALE_FACTOR:
			if ( DT_GetToken( cPtr, state, scaleFactorString ) )
			{
				tScaleFactor = atof( scaleFactorString.c_str() );
				state = PS_ENTRY;
			}
			break;
		case PS_ENTRY:
			g_detailVector.push_back( new DetailMap( diffuseName, detailName, sScaleFactor, tScaleFactor, 0, 0 ) );
			state = PS_DIFFUSE_NAME;
			break;
		default:
			break;
		}
	}
	if ( state == PS_ERROR )
		Con_Printf( "Error parsing detail texture file.\n" );
}

void DT_LoadDetailMapFile( char *levelName )
{
	if ( !detTexSupported )
		return;
	if ( !r_detailtextures.value )
	{
		g_detTexLoaded = false;
		g_levelName = levelName;
		return;
	}
	g_detTexLoaded = true;
	if ( !g_demandLoad )
		g_decalTexIDs.clear();

	std::vector<DetailMap *>::size_type idx, length = g_detailVector.size();
	for ( idx = 0; idx < length; ++idx )
	{
		delete g_detailVector[idx];
		g_detailVector[idx] = NULL;
	}
	g_detailVector.clear();
	g_idMap.clear();
	g_detailNameToIdMap.clear();
	g_detailLoadFailedMap.clear();

	FileHandle_t fileHandle;
	std::string fileName( "maps/" );
	fileName += std::string( levelName ) + std::string( "_detail.txt" );
	fileHandle = FS_Open( fileName.c_str(), "rb" );
	if ( !fileHandle )
	{
		Con_Printf( "No detail texture mapping file: %s\n", fileName.c_str() );
		return;
	}
	unsigned int fileSize = FS_FileSize( fileName.c_str() );
	char *pBuffer = new char[fileSize + 10];
	unsigned int numberBytesRead;
	int readSuccess = FS_Read( pBuffer, fileSize, 1, fileHandle );
	if ( readSuccess <= 0 )
	{
		Con_Printf( "Detail texture mapping file read failed\n" );
		return;
	}
	FS_Close( fileHandle );
	pBuffer[fileSize] = EOF;
	DT_Parse( pBuffer );
	delete[] pBuffer;
}

const char *DT_GetDetailTextureName( char *diffuseName )
{
	std::string detailName;
	static char buffer[128];
	std::vector<DetailMap *>::size_type idx, length = g_detailVector.size();
	for ( idx = 0; idx < length; idx++ )
	{
		if ( !stricmp( diffuseName, g_detailVector[idx]->getDiffuseName().c_str() ) )
		{
			detailName = g_detailVector[idx]->getDetailName();
			break;
		}
	}
	if ( detailName.size() )
	{
		strcpy( buffer, detailName.c_str() );
		return buffer;
	}
	return NULL;
}

static GLint loadTextureFile( const char *filename )
{
	int width, height;
	byte *data = (byte *)malloc( 512 * 512 * 4 );
	GLint txID = -1;
	char newFileName[4096];
	snprintf( newFileName, sizeof( newFileName ), "gfx/%s.tga", filename );
	if ( data )
	{
		if ( LoadTGA2( newFileName, data, 512 * 512 * 4, &width, &height, false ) )
			txID = GL_LoadTexture2( (char *)filename, GLT_SPRITE, width, height, data, true, 4, NULL, GL_LINEAR_MIPMAP_LINEAR );
	}
	if ( data )
		free( data );
	return txID;
}

void DT_LoadDetailTexture( char *diffuseName, int diffuseId )
{
	int detailId;
	std::string detailName;
	std::vector<DetailMap *>::size_type idx, length = g_detailVector.size();
	std::map<std::string, int>::iterator iter;
	static bool once = true;

	if ( !detTexSupported )
		return;
	if ( !r_detailtextures.value )
	{
		g_decalTexIDs.push_back( std::pair<std::string, int>( diffuseName, diffuseId ) );
		return;
	}
	for ( idx = 0; idx < length; idx++ )
	{
		if ( !stricmp( diffuseName, g_detailVector[idx]->getDiffuseName().c_str() ) )
		{
			detailName = g_detailVector[idx]->getDetailName();
			iter = g_detailLoadFailedMap.find( detailName );
			if ( iter != g_detailLoadFailedMap.end() )
				return;
			iter = g_detailNameToIdMap.find( detailName );
			if ( iter == g_detailNameToIdMap.end() )
			{
				detailId = loadTextureFile( detailName.c_str() );
				if ( detailId != -1 )
				{
					g_detailVector[idx]->setOglTextureId( diffuseId );
					g_detailVector[idx]->setOglDetailId( detailId );
					g_idMap.insert( std::pair<int, DetailMap *>( diffuseId, g_detailVector[idx] ) );
					g_detailNameToIdMap.insert( std::pair<std::string, int>( detailName, detailId ) );
				}
				else
				{
					Con_Printf( "Detail texture map load failed: %s\n", detailName.c_str() );
					g_detailLoadFailedMap.insert( std::pair<std::string, int>( detailName, 0 ) );
				}
			}
			else
			{
				g_detailVector[idx]->setOglTextureId( diffuseId );
				g_detailVector[idx]->setOglDetailId( iter->second );
				g_idMap.insert( std::pair<int, DetailMap *>( diffuseId, g_detailVector[idx] ) );
			}
			break;
		}
	}
}

int DT_SetRenderState( int diffuseId )
{
	DetailMap *pDetail;
	bool bind = false, scale = false;
	if ( !detTexSupported || !r_detailtextures.value )
		return 0;
	if ( !g_detTexLoaded )
	{
		Con_Printf( "Loading Detail Textures...\n" );
		g_demandLoad = true;
		DT_LoadDetailMapFile( (char *)g_levelName.c_str() );
		for ( int i = 0; i < g_decalTexIDs.size(); i++ )
		{
			std::pair<std::string, int> p = g_decalTexIDs[i];
			DT_LoadDetailTexture( (char *)p.first.c_str(), p.second );
		}
		g_detTexLoaded = true;
		g_demandLoad = false;
	}
	std::map<int, DetailMap *>::iterator iter = g_idMap.find( diffuseId );
	if ( iter != g_idMap.end() )
		pDetail = iter->second;
	else
		return 0;
	if ( !pDetail->getOglDetailId() || !pDetail->getOglTextureId() )
		return 0;
	qglSelectTextureSGIS( TEXTURE2_SGIS );
	qglEnable( GL_TEXTURE_2D );
	if ( lastDetTex == -1 || lastDetTex != pDetail->getOglDetailId() )
	{
		bind = true;
		lastDetTex = pDetail->getOglDetailId();
	}
	if ( lastDetSScale != pDetail->getSScale() || lastDetTScale != pDetail->getTScale() )
	{
		scale = true;
		lastDetSScale = pDetail->getSScale();
		lastDetTScale = pDetail->getTScale();
	}
	if ( bind )
		qglBindTexture( GL_TEXTURE_2D, pDetail->getOglDetailId() );
	if ( scale )
	{
		qglMatrixMode( GL_TEXTURE );
		qglLoadIdentity();
		qglScalef( pDetail->getSScale(), pDetail->getTScale(), 1.0f );
		qglMatrixMode( GL_MODELVIEW );
	}
	return 1;
}

void DT_SetTextureCoordinates( float u, float v )
{
	qglMTexCoord2fSGIS( TEXTURE2_SGIS, u, v );
}

void DT_ClearRenderState( void )
{
	qglSelectTextureSGIS( TEXTURE2_SGIS );
	qglDisable( GL_TEXTURE_2D );
	qglSelectTextureSGIS( TEXTURE1_SGIS );
}
#endif
