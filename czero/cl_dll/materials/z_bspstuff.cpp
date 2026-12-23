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
#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "pm_defs.h"
#include "event_api.h"
#include "z_bspstuff.h"
#include "z_materials.h"

byte *mod_base;
char g_szDesiredMaterialNames[MAX_DESIRED_MATERIALS][64];
int g_iDesiredMaterials;

bool TextureNameInList( char *pTextureName )
{
	bool bFoundIt = false;

	for ( int i = 0; i < g_iDesiredMaterials; i++ )
	{
		if ( !strcmp( pTextureName, g_szDesiredMaterialNames[i] ) )
		{
			bFoundIt = true;
			break;
		}
	}
	return bFoundIt;
}

void LoadTextures( lump_t *l )
{
	int x;
	dmiptexlump_t *m;
	g_iDesiredMaterials = 0;
	m = (dmiptexlump_t *)(mod_base + l->fileofs);

	// The original expects trusted BSP offsets and at most 512 distinct names.
	for ( x = 0; x < m->nummiptex; x++ )
	{
		miptex_t *mt;
		int ofs = m->dataofs[x];
		mt = (miptex_t *)((byte *)m + ofs);
		if ( !mt )
			continue;

		int iLength = strlen( mt->name );
		char *pTextName = new char[iLength + 1];
		g_pMaterialSystemPointer->FixTextureName( mt->name, pTextName );

		if ( !TextureNameInList( pTextName ) && g_pMaterialSystemPointer->IsValidMaterialName( pTextName ) )
		{
			strcpy( g_szDesiredMaterialNames[g_iDesiredMaterials], pTextName );
			g_iDesiredMaterials++;
		}
		if ( pTextName )
			delete [] pTextName;
	}
}

void LoadTextureLump( char *map )
{
	dheader_t *header_bsp;
	unsigned int *buf;
	int length;

	buf = (unsigned int *)gEngfuncs.COM_LoadFile( map, 4, &length );
	if ( !buf )
		return;
	header_bsp = (dheader_t *)buf;
	mod_base = (byte *)buf;
	LoadTextures( &header_bsp->lumps[LUMP_TEXTURES] );
}
