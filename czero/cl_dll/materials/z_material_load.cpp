/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#include <ctype.h>
#include "../../../common/compiler.h"
#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "pm_defs.h"
#include "event_api.h"
#include "z_bspstuff.h"
#include "z_materials.h"

extern "C"
{
#include "pm_shared.h"
}
#include "pm_materials.h"

CMaterialSystem g_pMaterialSystem;
CMaterialSystem *g_pMaterialSystemPointer = &g_pMaterialSystem;

extern cvar_t *mat_autocreate;
extern cvar_t *mat_writerrorfile;

char *g_PFile;

void COM_FileBase( const char *in, char *out );

char *MAT_FindMaterialFromTxt( char *szOriginalName )
{
	char szTextName[64];
	char pMatType;
	strcpy( szTextName, szOriginalName );
	pMatType = PM_FindTextureType( szOriginalName );
	switch ( pMatType )
	{
	case CHAR_TEX_CONCRETE: return "concrete";
	case CHAR_TEX_DIRT: return "dirt";
	case CHAR_TEX_METAL: return "metal";
	case CHAR_TEX_SNOW: return "snow";
	case CHAR_TEX_SLOSH: return "slosh";
	case CHAR_TEX_TILE: return "tile";
	case CHAR_TEX_VENT: return "metal";
	case CHAR_TEX_WOOD: return "wood";
	case 'X': return "paper";
	case CHAR_TEX_GLASS: return "glass";
	default: return "generic";
	}
}

HLSDK_NO_INLINE bool CMaterialSystem::AddMaterial( char *szTexName )
{
	if ( m_iElements >= MAX_DESIRED_MATERIALS || !szTexName[0] )
		return false;

	++m_iElements;
	if ( !pFirst )
	{
		pFirst = new CMaterial;
		pFirst->m_iIndex = m_iElements;
		strcpy( pFirst->m_szName, szTexName );
		pCurrent = pFirst;
	}
	else
	{
		pCurrent->pNext = new CMaterial;
		pCurrent->pNext->m_iIndex = m_iElements;
		strcpy( pCurrent->pNext->m_szName, szTexName );
		pCurrent = pCurrent->pNext;
	}
	return true;
}

void CMaterialSystem::ClearMaterials()
{
	if ( !pFirst )
		return;

	CMaterial *pTemp = pFirst->pNext;
	while ( pTemp )
	{
		CMaterial *pTemp2 = pTemp->pNext;
		delete pTemp->pMaterial;
		pTemp->pMaterial = NULL;
		if ( pCurrent == pTemp )
			pCurrent = NULL;
		delete pTemp;
		m_iElements--;
		pTemp = pTemp2;
	}

	if ( pFirst )
	{
		delete pFirst->pMaterial;
		pFirst->pMaterial = NULL;
		delete pFirst;
		m_iElements--;
		pFirst = NULL;
	}
}

bool CMaterialSystem::CheckMaterial( char *szName )
{
	if ( !pFirst )
		return false;

	CMaterial *pTemp = pFirst;

	while ( pTemp )
	{
		if ( !stricmp( pTemp->m_szName, szName ) )
			return true;
		pTemp = pTemp->pNext;
	}
	return false;
}

materials_t *CMaterialSystem::GetMaterialByIndex( int iIndex )
{
	if ( !pFirst )
		return NULL;

	CMaterial *pTemp = pFirst;

	while ( pTemp )
	{
		if ( pTemp->m_iIndex == iIndex )
			return pTemp->pMaterial;
		pTemp = pTemp->pNext;
	}
	return NULL;
}

int CMaterialSystem::GetMaterialIndex( char *szName )
{
	if ( !pFirst )
		return -1;

	CMaterial *pTemp = pFirst;

	while ( pTemp )
	{
		if ( !stricmp( pTemp->m_szName, szName ) )
			return pTemp->m_iIndex;
		pTemp = pTemp->pNext;
	}
	return -1;
}

void CMaterialSystem::FixTextureName( const char *pTextureIn, char *pTextOut )
{
	if ( *pTextureIn == '-' || *pTextureIn == '+' )
		pTextureIn += 2;
	if ( *pTextureIn == '{' || *pTextureIn == '!' || *pTextureIn == '~' || *pTextureIn == ' ' )
		pTextureIn++;
	strcpy( pTextOut, pTextureIn );
}

int CMaterialSystem::GetMaterialIndexAtPos( pmtrace_t *ptr, float *vecSrc, float *vecEnd )
{
	char *pTextureName = (char *)gEngfuncs.pEventAPI->EV_TraceTexture( ptr->ent, vecSrc, vecEnd );
	if ( !pTextureName )
		return -1;
	char pTextName[64];
	FixTextureName( pTextureName, pTextName );
	int iIndex = g_pMaterialSystemPointer->GetMaterialIndex( pTextName );
	return iIndex;
}

bool CMaterialSystem::ShouldLoad( char *pTextureName )
{
	if ( !IsValidMaterialName( pTextureName ) )
		return false;
	if ( g_pMaterialSystemPointer->CheckMaterial( pTextureName ) )
		return false;
	return true;
}

bool CMaterialSystem::IsValidMaterialName( char *pTextureName )
{
	if ( !stricmp( pTextureName, "aaatrigger" ) )
		return false;
	if ( !stricmp( pTextureName, "invisible" ) )
		return false;
	if ( !stricmp( pTextureName, "sky" ) )
		return false;
	if ( !stricmp( pTextureName, "hint" ) )
		return false;
	if ( !stricmp( pTextureName, "skip" ) )
		return false;
	if ( !stricmp( pTextureName, "black" ) )
		return false;
	if ( !stricmp( pTextureName, "white" ) )
		return false;
	if ( !stricmp( pTextureName, "yellow" ) )
		return false;
	if ( !stricmp( pTextureName, "red" ) )
		return false;
	if ( !stricmp( pTextureName, "blue" ) )
		return false;
	// Inferred repeat in the gap before "translucent". Scout folds it away.
	if ( !stricmp( pTextureName, "blue" ) )
		return false;
	if ( !stricmp( pTextureName, "translucent" ) )
		return false;
	if ( !stricmp( pTextureName, "fade" ) )
		return false;
	if ( !stricmp( pTextureName, "fade2" ) )
		return false;
	if ( !stricmp( pTextureName, "clip" ) )
		return false;
	if ( !stricmp( pTextureName, "origin" ) )
		return false;
	return true;
}

void MAT_FlushAndReload()
{
	gEngfuncs.Con_DPrintf( "\nFlushing All Materials...\n" );
	LoadLevelMaterials();
	if ( mat_autocreate->value == 1 )
		gEngfuncs.Cvar_SetValue( "mat_autocreate", 0 );
}

void LoadMaterialFromNameList()
{
	if ( !g_PFile )
		return;

	char token[1024];
	// The repeated stream test is inferred. Scout emits one entry check.

	if ( g_PFile )
	{
		do
		{
			g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
			if ( !stricmp( token, "texture" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				int iLength = strlen( token );
				char *pTextName = new char[iLength + 1];
				g_pMaterialSystemPointer->FixTextureName( token, pTextName );

				if ( TextureNameInList( pTextName ) )
				{
					if ( !g_pMaterialSystemPointer->LoadMaterial( token ) )
						g_pMaterialSystemPointer->m_MatFIO.WriteToErrorFile( token, "Couldn't Load Material\n" );
				}

				if ( pTextName )
					delete [] pTextName;
			}
		} while ( g_PFile );
	}
}

void CMaterialSystem::CopyMaterials( CMaterialSystem *pMaterialList )
{
	CMaterial *pCopy = pMaterialList->pFirst;
	while ( pCopy )
	{
		if ( !CheckMaterial( pCopy->m_szName ) )
		{
			if ( AddMaterial( pCopy->m_szName ) )
			{
				if ( pCurrent )
				{
					pCurrent->pNext = NULL;
					pCurrent->pMaterial = NULL;
					pCurrent->pMaterial = new materials_t;
					memset( pCurrent->pMaterial, 0, sizeof( materials_t ) );
					memcpy( pCurrent->pMaterial, pCopy->pMaterial, sizeof( materials_t ) );
				}
			}
		}
		pCopy = pCopy->pNext;
	}
}

void CreateMaterialFile( char *levelname )
{
	FILE *fp;
	char filename[256];

	sprintf( filename, "%s/materials/%s.mat", gEngfuncs.pfnGetGameDirectory(), levelname );
	fp = fopen( filename, "w+" );
	if ( fp )
	{
		for ( int i = 0; i < g_iDesiredMaterials; i++ )
		{
			if ( g_pMaterialSystemPointer->ShouldLoad( g_szDesiredMaterialNames[i] ) )
			{
				char *pTextureName = g_szDesiredMaterialNames[i];
				fprintf( fp, "texture \"%s\"\n[\n\tmaterial\n\t{\n\t\ttype \"%s\"\n\t}\n]\n",
					pTextureName, MAT_FindMaterialFromTxt( pTextureName ) );
				g_pMaterialSystemPointer->m_iNewMaterials++;
			}
		}
		fclose( fp );
	}

	// The engine search path can still supply the file when creation fails.
	sprintf( filename, "materials/%s.mat", levelname );
	g_PFile = (char *)gEngfuncs.COM_LoadFile( filename, 5, NULL );
}

void LoadLevelMaterials()
{
	char current_level[32];
	char szFileName[128];
	const char *tempName = gEngfuncs.pfnGetLevelName();
	if ( !tempName[0] )
		return;
	gEngfuncs.pfnAddCommand( "mat_reload", MAT_FlushAndReload );

	CMaterialSystem *pDefaultMaterials = new CMaterialSystem;
	g_pMaterialSystemPointer = pDefaultMaterials;
	g_PFile = (char *)gEngfuncs.COM_LoadFile( "materials/czero.mat", 5, NULL );
	LoadTextureLump( (char *)gEngfuncs.pfnGetLevelName() );
	LoadMaterialFromNameList();
	gEngfuncs.COM_FreeFile( g_PFile );
	g_PFile = NULL;

	COM_FileBase( tempName, current_level );
	sprintf( szFileName, "materials/%s.mat", current_level );
	g_PFile = (char *)gEngfuncs.COM_LoadFile( szFileName, 5, NULL );
	if ( !g_PFile && mat_autocreate->value == 1 )
		CreateMaterialFile( current_level );

	g_pMaterialSystemPointer = &g_pMaterialSystem;
	g_pMaterialSystemPointer->ClearMaterials();
	LoadMaterialFromNameList();
	g_pMaterialSystemPointer->CopyMaterials( pDefaultMaterials );
	gEngfuncs.COM_FreeFile( g_PFile );
	g_PFile = NULL;

	if ( mat_autocreate->value == 1 )
	{
		gEngfuncs.Con_DPrintf( "--------------------------------------------\n"
			"%d Materials Loaded Successfully.\n"
			"%d New Materials Created.\n"
			"%d Materials Failed to Load.\n"
			"--------------------------------------------\n",
			g_pMaterialSystemPointer->m_iElements,
			g_pMaterialSystemPointer->m_iNewMaterials,
			g_iDesiredMaterials - g_pMaterialSystemPointer->m_iElements );
		gEngfuncs.Cvar_SetValue( "mat_autocreate", 0 );
	}
	else
	{
		gEngfuncs.Con_DPrintf( "--------------------------------------------\n"
			"%d Materials Loaded Successfully.\n"
			"%d Materials Failed to Load.\n"
			"--------------------------------------------\n",
			g_pMaterialSystemPointer->m_iElements,
			g_iDesiredMaterials - g_pMaterialSystemPointer->m_iElements );
	}

	delete pDefaultMaterials;
}

enum materialtype_e
{
	MAT_CONCRETE = 1,
	MAT_METAL = 2,
	MAT_DIRT = 3,
	MAT_TILE = 4,
	MAT_SLOSH = 5,
	MAT_GLASS = 6,
	MAT_SNOW = 7,
	MAT_PAPER = 8,
	MAT_GRASS = 9,
	MAT_CUSTOM = 10,
	MAT_GENERIC = 11,
	MAT_WOOD = 12,
};

int MAT_GetMaterialIndexByType( char *pMaterialType )
{
	if ( !stricmp( pMaterialType, "concrete" ) )
		return MAT_CONCRETE;
	if ( !stricmp( pMaterialType, "metal" ) )
		return MAT_METAL;
	if ( !stricmp( pMaterialType, "dirt" ) )
		return MAT_DIRT;
	if ( !stricmp( pMaterialType, "tile" ) )
		return MAT_TILE;
	if ( !stricmp( pMaterialType, "slosh" ) )
		return MAT_SLOSH;
	if ( !stricmp( pMaterialType, "glass" ) )
		return MAT_GLASS;
	if ( !stricmp( pMaterialType, "snow" ) )
		return MAT_SNOW;
	if ( !stricmp( pMaterialType, "paper" ) )
		return MAT_PAPER;
	if ( !stricmp( pMaterialType, "grass" ) )
		return MAT_GRASS;
	if ( !stricmp( pMaterialType, "custom" ) )
		return MAT_CUSTOM;
	if ( !stricmp( pMaterialType, "generic" ) )
		return MAT_GENERIC;
	if ( !stricmp( pMaterialType, "wood" ) )
		return MAT_WOOD;
	return MAT_GENERIC;
}

int MAT_GetRenderMode( char *token )
{
	if ( !stricmp( token, "kRenderNormal" ) )
		return kRenderNormal;
	if ( !stricmp( token, "kRenderTransColor" ) )
		return kRenderTransColor;
	if ( !stricmp( token, "kRenderTransTexture" ) )
		return kRenderTransTexture;
	if ( !stricmp( token, "kRenderGlow" ) )
		return kRenderGlow;
	if ( !stricmp( token, "kRenderTransAlpha" ) )
		return kRenderTransAlpha;
	if ( !stricmp( token, "kRenderTransAdd" ) )
		return kRenderTransAdd;
	return atoi( token );
}



bool MAT_SetDefaults( int iMaterialType, materials_t *pMat )
{
	char *pfile;
	char szMaterial[64];
	char DefaultMaterialFolder[128];

	switch ( iMaterialType )
	{
	case MAT_CONCRETE: strcpy( szMaterial, "concrete" ); break;
	case MAT_METAL: strcpy( szMaterial, "metal" ); break;
	case MAT_DIRT: strcpy( szMaterial, "dirt" ); break;
	case MAT_TILE: strcpy( szMaterial, "tile" ); break;
	case MAT_SLOSH: strcpy( szMaterial, "slosh" ); break;
	case MAT_GLASS: strcpy( szMaterial, "glass" ); break;
	case MAT_SNOW: strcpy( szMaterial, "snow" ); break;
	case MAT_PAPER: strcpy( szMaterial, "paper" ); break;
	case MAT_GRASS: strcpy( szMaterial, "grass" ); break;
	case MAT_CUSTOM: strcpy( szMaterial, "custom" ); break;
	case MAT_GENERIC: strcpy( szMaterial, "generic" ); break;
	case MAT_WOOD: strcpy( szMaterial, "wood" ); break;
	}

	sprintf( DefaultMaterialFolder, "materials/defaults/%s.mat", szMaterial );
	pfile = (char *)gEngfuncs.COM_LoadFile( DefaultMaterialFolder, 5, NULL );
	if ( !pfile )
		return false;

	char token[1024];
	while ( (pfile = gEngfuncs.COM_ParseFile( pfile, token )) != NULL )
	{
		if ( !stricmp( token, "debris" ) )
		{
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			if ( stricmp( token, "{" ) )
			{
				gEngfuncs.Con_Printf( "Error parsing material file %s. ( expected { )\n", szMaterial );
				return false;
			}

			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			while ( stricmp( token, "}" ) )
			{
				if ( !stricmp( token, "size" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flSize = atof( token );
				}
				else if ( !stricmp( token, "spritenum" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iDebriSpriteNum = atoi( token );
				}
				else if ( !stricmp( token, "scalespeed" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flScaleSpeed = atof( token );
				}
				else if ( !stricmp( token, "brightness" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flBrightness = atof( token );
				}
				else if ( !stricmp( token, "fadespeed" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flFadeSpeed = atof( token );
				}
				else if ( !stricmp( token, "life" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flLife = atof( token );
				}
				else if ( !stricmp( token, "original_gravity" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flGravity = atof( token );
				}
				else if ( !stricmp( token, "afterdamp_gravity" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flAfterDampGravity = atof( token );
				}
				else if ( !stricmp( token, "damp_vel_mod" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flDampingVelocity = atof( token );
				}
				else if ( !stricmp( token, "sprite" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					int iLength;
					char szSprite[64];
					memset( szSprite, 0, sizeof( szSprite ) );
					COM_FileBase( token, szSprite );
					iLength = strlen( szSprite );
					if ( isdigit( szSprite[iLength - 1] ) )
						szSprite[iLength - 1] = 0;
					sprintf( pMat->m_szTextName, "sprites/%s.spr", szSprite );
				}
				else if ( !stricmp( token, "rendermode" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iRendermode = MAT_GetRenderMode( token );
				}
				else if ( !stricmp( token, "flags" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iCollisionFlags = atoi( token );
				}
				else if ( !stricmp( token, "afterdamp_flags" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iAfterDampFlags = atoi( token );
				}
				else if ( !stricmp( token, "velmod" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flVelMod = atof( token );
				}
				else if ( !stricmp( token, "color" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vColor[0] = atof( token );
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vColor[1] = atof( token );
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vColor[2] = atof( token );
				}
				else if ( !stricmp( token, "damping_time" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flDampingTime = atof( token );
				}
				else if ( !stricmp( token, "allow" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iSpawnDebris = atoi( token );
				}
				else
				{
					gEngfuncs.Con_Printf( "Error parsing material file %s. ( %s unknown )\n", szMaterial, token );
					return false;
				}
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
		}
		else if ( !stricmp( token, "smoke" ) )
		{
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			if ( stricmp( token, "{" ) )
			{
				gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( expected { )\n", szMaterial );
				return false;
			}

			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			while ( stricmp( token, "}" ) )
			{
				if ( !stricmp( token, "allow" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iSpawnSmoke = atoi( token );
				}
				else if ( !stricmp( token, "color" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vSmokeColor.x = atof( token );
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vSmokeColor.y = atof( token );
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_vSmokeColor.z = atof( token );
				}
				else
				{
					gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( %s unknown )\n", szMaterial, token );
					return false;
				}
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
		}
		else if ( !stricmp( token, "sparks" ) )
		{
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			if ( stricmp( token, "{" ) )
			{
				gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( expected { )\n", szMaterial );
				return false;
			}

			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			while ( stricmp( token, "}" ) )
			{
				if ( !stricmp( token, "allow" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iSpawnSparks = atoi( token );
				}
				else
				{
					gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( %s unknown )\n", szMaterial, token );
					return false;
				}
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
		}
		else if ( !stricmp( token, "impacts" ) )
		{
			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			if ( stricmp( token, "{" ) )
			{
				gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( expected { )\n", szMaterial );
				return false;
			}

			pfile = gEngfuncs.COM_ParseFile( pfile, token );
			while ( stricmp( token, "}" ) )
			{
				if ( !stricmp( token, "allow" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iSpawnImpacts = atoi( token );
				}
				else if ( !stricmp( token, "decalname" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					strcpy( pMat->m_szBulletImpactName, token );
				}
				else if ( !stricmp( token, "minscale" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flMinScale = atof( token );
				}
				else if ( !stricmp( token, "maxscale" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_flMaxScale = atof( token );
				}
				else if ( !stricmp( token, "decalnum" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_iDecalNum = atoi( token );
				}
				else if ( !stricmp( token, "randomflip" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					pMat->m_bRandomFlip = atoi( token );
				}
				else
				{
					gEngfuncs.Con_DPrintf( "Error parsing material file %s. ( %s unknown )\n", szMaterial, token );
					return false;
				}
				pfile = gEngfuncs.COM_ParseFile( pfile, token );
			}
		}
	}

	switch ( iMaterialType )
	{
	case MAT_CONCRETE: pMat->m_chMaterialType = 'C'; break;
	case MAT_METAL: pMat->m_chMaterialType = 'M'; break;
	case MAT_DIRT: pMat->m_chMaterialType = 'D'; break;
	case MAT_TILE: pMat->m_chMaterialType = 'T'; break;
	case MAT_SLOSH: pMat->m_chMaterialType = 'S'; break;
	case MAT_GLASS: pMat->m_chMaterialType = 'Y'; break;
	case MAT_SNOW: pMat->m_chMaterialType = 'N'; break;
	case MAT_PAPER: pMat->m_chMaterialType = 'X'; break;
	case MAT_GRASS: pMat->m_chMaterialType = 'A'; break;
	case MAT_CUSTOM: pMat->m_chMaterialType = 'K'; break;
	case MAT_WOOD: pMat->m_chMaterialType = 'W'; break;
	default: pMat->m_chMaterialType = PM_FindTextureType( pMat->m_szOriginalName ); break;
	}

	// The parser advances the original pointer through EOF.
	gEngfuncs.COM_FreeFile( pfile );
	return true;
}

void CMaterialFIO::WriteToErrorFile( char *pTextureName, char *szError, ... )
{
	char filename[256];
	va_list argptr;
	static char string[1024];
	char current_level[32];

	if ( !mat_writerrorfile->value )
		return;

	COM_FileBase( gEngfuncs.pfnGetLevelName(), current_level );
	sprintf( filename, "%s/materials/%s.error", gEngfuncs.pfnGetGameDirectory(), current_level );

	va_start( argptr, szError );
	vsprintf( string, szError, argptr );
	va_end( argptr );

	FILE *fp = fopen( filename, "a+" );
	if ( fp )
	{
		fprintf( fp, "%s: %s\n", pTextureName, string );
		fclose( fp );
	}
}

bool CMaterialSystem::LoadMaterial( char *pTextureName )
{
	materials_t *pNewMaterial;
	int iMaterialType = 0;
	char szMaterialType[64];
	char token[1024];
	bool bMoreToCome = true;

	if ( !pTextureName[0] )
	{
		m_MatFIO.WriteToErrorFile( pTextureName, "Trying to load material with no name!" );
		return false;
	}
	if ( !g_PFile )
	{
		m_MatFIO.WriteToErrorFile( pTextureName, "Couldn't find material (enable mat_autocreate to create it automatically)" );
		return false;
	}

	g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
	if ( !g_pMaterialSystemPointer->AddMaterial( pTextureName ) )
	{
		m_MatFIO.WriteToErrorFile( pTextureName, "Couldn't create material (God knows why)" );
		return false;
	}

	g_pMaterialSystemPointer->pCurrent->pMaterial = new materials_t;
	memset( g_pMaterialSystemPointer->pCurrent->pMaterial, 0, sizeof( materials_t ) );
	pNewMaterial = g_pMaterialSystemPointer->pCurrent->pMaterial;
	pNewMaterial->m_iIndex = g_pMaterialSystemPointer->m_iElements;
	strcpy( pNewMaterial->m_szOriginalName, pTextureName );

	// The repeated stream check is inferred. Scout folds it away.
	// An initial closing bracket takes the original no-progress path.
	while ( g_PFile && bMoreToCome )
	{
		if ( !g_PFile )
			continue;

		while ( stricmp( token, "]" ) )
		{
			g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );

			if ( !stricmp( token, "material" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				if ( stricmp( token, "{" ) )
				{
					m_MatFIO.WriteToErrorFile( pTextureName, "expected { found %s", token );
					return false;
				}

				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				while ( stricmp( token, "}" ) )
				{
					if ( !stricmp( token, "type" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						strcpy( szMaterialType, token );
						iMaterialType = MAT_GetMaterialIndexByType( szMaterialType );
						MAT_SetDefaults( iMaterialType, pNewMaterial );
					}
					else
					{
						m_MatFIO.WriteToErrorFile( pTextureName, "%s unknown", token );
						return false;
					}
					g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				}
			}
			else if ( !stricmp( token, "debris" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				if ( stricmp( token, "{" ) )
				{
					m_MatFIO.WriteToErrorFile( pTextureName, "expected { found %s", token );
					return false;
				}

				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				while ( stricmp( token, "}" ) )
				{
					if ( !stricmp( token, "size" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flSize = atof( token );
					}
					else if ( !stricmp( token, "spritenum" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iDebriSpriteNum = atoi( token );
					}
					else if ( !stricmp( token, "scalespeed" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flScaleSpeed = atof( token );
					}
					else if ( !stricmp( token, "brightness" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flBrightness = atof( token );
					}
					else if ( !stricmp( token, "fadespeed" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flFadeSpeed = atof( token );
					}
					else if ( !stricmp( token, "life" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flLife = atof( token );
					}
					else if ( !stricmp( token, "original_gravity" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flGravity = atof( token );
					}
					else if ( !stricmp( token, "afterdamp_gravity" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flAfterDampGravity = atof( token );
					}
					else if ( !stricmp( token, "damp_vel_mod" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flDampingVelocity = atof( token );
					}
					else if ( !stricmp( token, "sprite" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						int iLength;
						char szSprite[64];
						memset( szSprite, 0, sizeof( szSprite ) );
						COM_FileBase( token, szSprite );
						iLength = strlen( szSprite );
						if ( isdigit( szSprite[iLength - 1] ) )
							szSprite[iLength - 1] = 0;
						sprintf( pNewMaterial->m_szTextName, "sprites/%s", szSprite );
					}
					else if ( !stricmp( token, "rendermode" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iRendermode = MAT_GetRenderMode( token );
					}
					else if ( !stricmp( token, "flags" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iCollisionFlags = atoi( token );
					}
					else if ( !stricmp( token, "afterdamp_flags" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iAfterDampFlags = atoi( token );
					}
					else if ( !stricmp( token, "velmod" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flVelMod = atof( token );
					}
					else if ( !stricmp( token, "color" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vColor[0] = atof( token );
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vColor[1] = atof( token );
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vColor[2] = atof( token );
					}
					else if ( !stricmp( token, "damping_time" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flDampingTime = atof( token );
					}
					else if ( !stricmp( token, "allow" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iSpawnDebris = atoi( token );
					}
					else
					{
						m_MatFIO.WriteToErrorFile( pTextureName, "( %s unknown )", token );
						return false;
					}
					g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				}
			}
			else if ( !stricmp( token, "smoke" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				if ( stricmp( token, "{" ) )
				{
					m_MatFIO.WriteToErrorFile( pTextureName, "expected { found %s", token );
					return false;
				}

				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				while ( stricmp( token, "}" ) )
				{
					if ( !stricmp( token, "allow" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iSpawnSmoke = atoi( token );
					}
					else if ( !stricmp( token, "color" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vSmokeColor.x = atof( token );
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vSmokeColor.y = atof( token );
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_vSmokeColor.z = atof( token );
					}
					else
					{
						m_MatFIO.WriteToErrorFile( pTextureName, "( %s unknown )", token );
						return false;
					}
					g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				}
			}
			else if ( !stricmp( token, "sparks" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				if ( stricmp( token, "{" ) )
				{
					m_MatFIO.WriteToErrorFile( pTextureName, "expected { found %s", token );
					return false;
				}

				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				while ( stricmp( token, "}" ) )
				{
					if ( !stricmp( token, "allow" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iSpawnSparks = atoi( token );
					}
					else
					{
						m_MatFIO.WriteToErrorFile( pTextureName, "( %s unknown )", token );
						return false;
					}
					g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				}
			}
			else if ( !stricmp( token, "impacts" ) )
			{
				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				if ( stricmp( token, "{" ) )
				{
					m_MatFIO.WriteToErrorFile( pTextureName, "expected { found %s", token );
					return false;
				}

				g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				while ( stricmp( token, "}" ) )
				{
					if ( !stricmp( token, "allow" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iSpawnImpacts = atoi( token );
					}
					else if ( !stricmp( token, "decalname" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						strcpy( pNewMaterial->m_szBulletImpactName, token );
					}
					else if ( !stricmp( token, "minscale" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flMinScale = atof( token );
					}
					else if ( !stricmp( token, "maxscale" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_flMaxScale = atof( token );
					}
					else if ( !stricmp( token, "decalnum" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_iDecalNum = atoi( token );
					}
					else if ( !stricmp( token, "randomflip" ) )
					{
						g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
						pNewMaterial->m_bRandomFlip = atoi( token );
					}
					else
					{
						m_MatFIO.WriteToErrorFile( pTextureName, "( %s unknown )", token );
						return false;
					}
					g_PFile = gEngfuncs.COM_ParseFile( g_PFile, token );
				}
			}

			if ( !stricmp( token, "]" ) )
			{
				bMoreToCome = false;
				break;
			}
		}
	}

	switch ( iMaterialType )
	{
	case MAT_CONCRETE: pNewMaterial->m_chMaterialType = 'C'; break;
	case MAT_METAL: pNewMaterial->m_chMaterialType = 'M'; break;
	case MAT_DIRT: pNewMaterial->m_chMaterialType = 'D'; break;
	case MAT_TILE: pNewMaterial->m_chMaterialType = 'T'; break;
	case MAT_SLOSH: pNewMaterial->m_chMaterialType = 'S'; break;
	case MAT_GLASS: pNewMaterial->m_chMaterialType = 'Y'; break;
	case MAT_SNOW: pNewMaterial->m_chMaterialType = 'N'; break;
	case MAT_PAPER: pNewMaterial->m_chMaterialType = 'X'; break;
	case MAT_GRASS: pNewMaterial->m_chMaterialType = 'A'; break;
	case MAT_CUSTOM: pNewMaterial->m_chMaterialType = 'K'; break;
	case MAT_WOOD: pNewMaterial->m_chMaterialType = 'W'; break;
	default: pNewMaterial->m_chMaterialType = PM_FindTextureType( pTextureName ); break;
	}
	return true;
}
